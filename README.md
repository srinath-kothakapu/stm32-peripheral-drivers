# STM32 peripheral drivers

[![tests](https://github.com/srinath-kothakapu/stm32-peripheral-drivers/actions/workflows/ci.yml/badge.svg)](https://github.com/srinath-kothakapu/stm32-peripheral-drivers/actions/workflows/ci.yml)

GPIO, UART, SPI, I2C and timer drivers for the STM32F446 (NUCLEO-F446RE), written in C directly on the registers, without HAL. A small application uses all of them: it reads a Si7021 temperature sensor over I2C, writes to a flash memory over SPI, and is controlled over the serial port.

| Driver | What it does |
|---|---|
| `gpio` | Mode, pull-up, open drain, alternate function, read, write, toggle |
| `uart` | Sends with timeout, receives by interrupt into a ring buffer, counts lost characters |
| `spi` | Master, 8 bit, mode 0 |
| `i2c` | Master, 100 kHz, reports missing answers, bus errors and timeouts |
| `timer` | 1 ms tick by interrupt |

No driver waits forever. If the hardware does not answer, the function returns an error.

## Commands on the serial port

| Command | Answer |
|---|---|
| `temp` | `temp: 25.00 C`, or for example `temp: error, no answer` |
| `id` | ID of the flash memory |
| `flash` | Writes 16 bytes and reads them back |
| `led` | Switches the LED |
| `time` | Milliseconds since the start, lost characters |

## Tests

There are 25 tests, see the [test report](docs/test-report.md) and the [known issues](docs/known-issues.md).

- 18 run on the PC. The registers are plain memory there, so faults like a hanging UART are easy to create.
- 7 run the real firmware in the [Renode](https://renode.io) emulator, with a sensor and a flash memory connected. Two of them test faults: damaged sensor data and a missing sensor.

To check the tests themselves, I planted six bugs one at a time. The first version found five. A wrong loop in the I2C read, which wrote one byte too many, was missed, so test I2C-05 was added. Now all six are found.

```
make                # firmware, needs arm-none-eabi-gcc
make test-host      # PC tests
make test-renode    # emulator tests, RENODE_TEST=/path/to/renode-test
make report         # writes docs/test-report.md
```

**It has not run on a real board yet.**

## On a real board

| Signal | Pin |
|---|---|
| Serial port (USB of the ST-LINK, 115200 baud) | PA2, PA3 |
| I2C clock, data (Si7021) | PB8, PB9 |
| SPI clock, MISO, MOSI, chip select (flash) | PB3, PB4, PB5, PB6 |
| LED | PA5 |

1. Flash `build/firmware.elf` and open the serial port.
2. Send `temp`, then unplug the sensor and send it again. The second answer has to be an error.
3. Look at the I2C lines with a logic analyzer: 100 kHz, address 0x40, NACK until the measurement is finished.
4. Send `time` twice, one minute apart, and compare with a clock.
