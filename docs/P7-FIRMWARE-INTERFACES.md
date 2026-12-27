# P7 firmware interfaces

Use `python3 MiniConsole/tools/build_doom.py --display tft --breakout-p3 --p7-interfaces` to check the P7 pin map alongside the existing breakout firmware. The build flag exposes declarations in `ExpansionInterfaces.h`. The compiler does not configure the GPIOs or initialize a driver.

| Circuit | GPIOs |
|---|---|
| microSD | Clock 14, controller out 15, controller in 16, select 38 |
| External radio on the shared SPI bus | Select 17 |
| Infrared | Transmit 39, receive 40 |

A future storage driver can implement the catalog interface and arbitrate the SPI bus with the expansion connector. The catalog reports program metadata. A future IR transport can implement the pulse interface with the 38 kHz carrier. Program installation, execution and IR transports are separate follow-up work.
