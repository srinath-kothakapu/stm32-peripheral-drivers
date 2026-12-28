# Known issues

| No. | Issue | Cause | What was done |
|---|---|---|---|
| 1 | In the emulator the millisecond tick is 0.1 % too fast (30 041 ms after 30 011 ms) | Renode 1.16.1 counts ARR steps, the reference manual says ARR + 1 | Driver left as the manual says, test SYS-07 allows 0.1 % |
| 2 | Renode's own Si7021 model sends no checksum, so the driver refused its data | The model sends two bytes, the real sensor three | Own model in `tests/renode/Si7021WithCrc.cs`, checksum test kept |
| 3 | Reading 1, 2 or more than 3 bytes over I2C was only tested on the PC, not in the emulator | The firmware only reads 3 bytes | Open, the order of ACK and STOP follows the reference manual |
| 4 | Nothing was measured on a real board: bus timing, pull-ups and clock accuracy are open | No board used so far | Open, steps are in the README |
| 5 | Timeouts are counted in loops, so their length depends on the clock and the compiler | Simple solution, works without a timer | Open |
