# Observation and verification summary

**Observed in native C peripheral models only — not Proteus.**

| Activity | Passed checks | Observed behavior |
|---|---:|---|
| UART | 6 | START enables LED, increments count; STOP freezes count; RESET restores defaults; STATUS and invalid commands handled |
| SPI | 6 | JEDEC ID EF 40 16; correct page boundaries and BUSY/WEL sequence; readback matches; restart preserves data; rollover erases dedicated sector; error paths halt writes |
| I2C | 5 | 0x27 address; correct 4-bit LCD init; updated RPM and temperature; IDLE; NACK and reconnect handled |

Reference timings (calculated, not measured): UART 115200 8N1 has nominal 8.68 us per bit, 86.8 us per 10-bit frame; SPI mode 0 at 4 MHz has nominal 0.25 us period; I2C 100 kHz has nominal 10 us period. Confirm using the Proteus logic analyser.

## Comparison

| Feature | UART | SPI | I2C |
|---|---|---|---|
| Clock | Asynchronous | Shared SCK | Shared SCL |
| Data lines | TX, RX | MOSI, MISO plus SCK and CS | SDA, SCL |
| Selection | Point-to-point | Chip select | Address |
| Lab speed | 115200 baud | 4 MHz | 100 kHz |
| Use case | Terminal / HMI | Flash logging | LCD / sensors |

## Remaining evidence

Build all three circuits in Proteus using compatible models and load the ELF or HEX. Record actual UART terminal + LED behavior, SPI terminal output plus CS/SCK/MOSI/MISO, and LCD behavior plus SCL/SDA. Save the three native Proteus projects and an actual working video. Reference wiring diagrams, ideal waveforms, and host-test replay are not a substitute for measured outputs.
