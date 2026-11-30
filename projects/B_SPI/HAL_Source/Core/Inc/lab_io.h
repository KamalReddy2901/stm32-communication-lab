#ifndef LAB_IO_H
#define LAB_IO_H
#include <stdint.h>
#include <stddef.h>
/* Backend contract: time in ms; transfers return 1 on success, 0 on error. */
void io_init(void);
uint32_t io_now(void);
void io_delay(uint32_t ms);
int io_rx(void);                       /* nonblocking; -1 if empty */
void io_tx(const char *s);
void io_led(int on);
void io_cs(int selected);              /* flash CS is active-low */
int io_spi(const uint8_t *tx, uint8_t *rx, size_t n);
int io_i2c(uint8_t addr7, const uint8_t *data, size_t n);
void lab_init(void);
void lab_step(void);
#endif
