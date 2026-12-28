*** Settings ***
Documentation     Runs the real firmware on an emulated STM32F4 with a Si7021 on I2C1 and a flash memory on SPI1.
Test Setup        Start Board
Test Teardown     Test Teardown
Suite Setup       Setup
Suite Teardown    Teardown
Resource          ${RENODEKEYWORDS}

*** Keywords ***
Start Board
    [Arguments]    ${sensor}=${True}
    Execute Command           include @${CURDIR}/Si7021WithCrc.cs
    Execute Command           mach create
    Execute Command           machine LoadPlatformDescription @${CURDIR}/board.repl
    IF    ${sensor}
        Execute Command       machine LoadPlatformDescription @${CURDIR}/sensor.repl
    END
    Create Terminal Tester    sysbus.usart2    timeout=3
    Execute Command           sysbus LoadELF @${CURDIR}/../../build/firmware.elf
    Start Emulation
    Wait For Line On Uart     ready

Send
    [Arguments]    ${command}    ${answer}
    Write Line To Uart        ${command}    waitForEcho=false
    Wait For Line On Uart     ${answer}

Milliseconds
    Write Line To Uart        time    waitForEcho=false
    ${m}=    Wait For Line On Uart    time: (\\d+) ms, lost characters: 0    treatAsRegex=true
    ${ms}=    Convert To Integer    ${m.Groups[0]}
    RETURN    ${ms}    ${m.Timestamp}

*** Test Cases ***
SYS-01 Unknown command shows the help
    Send    hello    commands: temp id flash led time

SYS-02 Temperature from the I2C sensor, also below zero
    FOR    ${set}    ${shown}    IN    25    25.0    0    0.0    -0.5    -0.5    -40    -40.0    85    85.0
        Execute Command           sysbus.i2c1.sensor Temperature ${set}
        Write Line To Uart        temp    waitForEcho=false
        ${m}=    Wait For Line On Uart    temp: (-?\\d+\\.\\d\\d) C    treatAsRegex=true
        Should Be True            abs(${m.Groups[0]} - (${set})) <= 0.02    set ${set}, shown ${m.Groups[0]}
    END

SYS-03 Damaged sensor data is refused, next reading works again
    Execute Command           sysbus.i2c1.sensor Temperature 25
    Execute Command           sysbus.i2c1.sensor DamageData true
    Send    temp    temp: error, wrong checksum
    Execute Command           sysbus.i2c1.sensor DamageData false
    Send    temp    temp: 2

SYS-04 Missing sensor is reported and the rest keeps working
    [Setup]    Start Board    sensor=${False}
    Send    temp    temp: error, no answer
    Send    id      flash id: 20

SYS-05 LED pin switches on and off
    Create Led Tester         sysbus.gpioPortA.led
    Assert Led State          false
    Send    led    led: toggled
    Assert Led State          true
    Send    led    led: toggled
    Assert Led State          false

SYS-06 Data written over SPI is read back and is in the memory
    Send    flash    flash: 16 bytes written and read back
    ${w}=    Execute Command    sysbus ReadDoubleWord 0x90001000
    Should Contain            ${w}    0x69726570    ignore_case=True

SYS-07 Timer interrupt counts milliseconds
    ${a}    ${t0}=    Milliseconds
    Test If Uart Is Idle      2
    ${b}    ${t1}=    Milliseconds
    ${real}=    Evaluate      float($t1) - float($t0)
    Log To Console            timer ${b - ${a}} ms, emulator ${real} ms
    # Renode counts ARR steps, the real chip ARR + 1 (see docs/known-issues.md), so 0.1 % is allowed here
    Should Be True            abs((${b} - ${a}) - ${real}) <= 3 + ${real} / 1000
