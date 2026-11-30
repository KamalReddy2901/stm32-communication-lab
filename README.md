# STM32F446RE Communication Lab — Elevium

Three independent industrial communication activities (20 November 2026).

| Activity | Interface | Application |
|---|---|---|
| A | USART1 115200 8N1 | Production line telemetry and START / STOP / RESET / STATUS |
| B | SPI1 4 MHz, mode 0 | W25Q32JV flash logger with verified readback |
| C | I2C1 100 kHz | PCF8574 / HD44780 16×2 status display |

## Build and test

- Run `bash tools/build_standalone.sh` with Clang, LLD and llvm-objcopy to produce ARM ELF, HEX and BIN for each activity.
- Run `bash tools/run_host_tests.sh` with a native C compiler. See [UART test results](host_tests/A_UART.txt), [SPI test results](host_tests/B_SPI.txt), [I2C test results](host_tests/C_I2C.txt), and [ARM build log](host_tests/arm_build.txt).
- Run `python3 tools/generate_reference_diagrams.py` with Matplotlib and NumPy installed to regenerate PNG and SVG reference wiring and nominal waveforms.
- For STM32 HAL, open the corresponding hand-authored IOC in CubeMX, confirm configuration, generate STM32CubeIDE code and copy the HAL_Source/Core files over generated Core files using `python tools/install_hal.py projects/A_UART /path/to/generated/project` (substitute the other activity names as needed).

## Wiring and simulation

Use STM32F446RE at HSI 16 MHz. All grounds common. Separate circuits.

- UART: PA9 TX to terminal RX, PA10 RX to terminal TX; PA5 to LED through 330 ohms to ground. Terminal 115200, 8N1, no flow control. Send commands followed by Enter.
- SPI: PA5 SCK, PA6 MISO, PA7 MOSI, PA4 active-low CS to W25Q32JV. Flash supply 3.3 V, WP# and HOLD# high. Attach diagnostic UART as above. Use dedicated erased flash; sector zero is erased at rollover. JEDEC EF 40 16 required.
- I2C: PB6 SCL, PB7 SDA, pull-ups to compatible 3.3 V logic or use level translation. PCF8574 address 0x27 (A0-A2 high); P0 RS, P1 RW, P2 E, P3 backlight, P4-P7 D4-D7. Connect HD44780 LCD and contrast adjustment. UART diagnostic terminal optional.

## Verification status

The original package's ARM builds succeeded and native peripheral-model tests passed 17 checks (UART 6, SPI 6, I2C 5), rerun on 30 November 2026. Machine readings are synthetic. Native tests are not Proteus simulations. HAL compilation, IOC import, and target execution are unverified. The standalone binaries are not HAL binaries. Native Proteus projects, measured waveform screenshots, and actual simulation video remain to be produced in Proteus. The separate assignment ZIP contains the PDF report, reference diagrams, prebuilt firmware and host-test walkthrough; those binary assets have not been uploaded here.

Repository: https://github.com/KamalReddy2901/stm32-communication-lab
