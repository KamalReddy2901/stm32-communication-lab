# A_UART

Build the standalone binaries from the repository root with `bash tools/build_standalone.sh`. Load the resulting HEX into a compatible STM32F446RE Proteus model at 16 MHz. These binaries use a register-level backend, not HAL; target simulation is unverified.

For HAL, open A_UART.ioc in CubeMX, check settings and generate STM32CubeIDE code, then use `python tools/install_hal.py projects/A_UART /path/to/generated/project`. Build in CubeIDE. The hand-authored IOC is not import-tested.
