# Test report

Made by `make report`, do not edit by hand.

**25 of 25 tests passed.** Not run on a real board yet.

| ID | What is tested | Where | Result |
|---|---|---|---|
| GPIO-01 | Setting up a pin leaves the other pins alone | PC | PASS |
| GPIO-02 | Alternate function goes to the right register | PC | PASS |
| GPIO-03 | Write, toggle and read a pin | PC | PASS |
| UART-01 | Baud rate register for 115200 at 16 MHz | PC | PASS |
| UART-02 | Received characters keep their order | PC | PASS |
| UART-03 | Full buffer: old characters stay, lost ones are counted | PC | PASS |
| UART-04 | Overrun is counted | PC | PASS |
| UART-05 | Sending gives up when the UART hangs | PC | PASS |
| SPI-01 | Control register for master, mode 0, 2 MHz | PC | PASS |
| SPI-02 | Transfer gives up when a flag never comes | PC | PASS |
| I2C-01 | Timing registers for 100 kHz at 16 MHz | PC | PASS |
| I2C-02 | Wrong arguments are refused before the bus is used | PC | PASS |
| I2C-03 | No answer: stop is sent and the flag is cleared | PC | PASS |
| I2C-04 | Busy bus, missing flag and bus error are reported | PC | PASS |
| I2C-05 | Reading 1 to 8 bytes writes exactly that many | PC | PASS |
| TIM-01 | Registers for a 1 ms tick | PC | PASS |
| TIM-02 | Tick counts, also when the counter wraps | PC | PASS |
| SENS-01 | Checksum and temperature for all 65536 raw values | PC | PASS |
| SYS-01 | Unknown command shows the help | Emulator | PASS |
| SYS-02 | Temperature from the I2C sensor, also below zero | Emulator | PASS |
| SYS-03 | Damaged sensor data is refused, next reading works again | Emulator | PASS |
| SYS-04 | Missing sensor is reported and the rest keeps working | Emulator | PASS |
| SYS-05 | LED pin switches on and off | Emulator | PASS |
| SYS-06 | Data written over SPI is read back and is in the memory | Emulator | PASS |
| SYS-07 | Timer interrupt counts milliseconds | Emulator | PASS |
