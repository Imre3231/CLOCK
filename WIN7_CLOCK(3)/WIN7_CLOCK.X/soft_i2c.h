/*******************************************************************************
 * soft_i2c.h - bit-banged I2C master, SDA = RE6 (pin 4), SCL = RE7 (pin 5)
 *
 * About 100 kHz. Pins are set up in Board_Init(). A failed transfer runs the
 * bus recovery and is retried once.
 ******************************************************************************/

#ifndef SOFT_I2C_H
#define SOFT_I2C_H

#include <stdbool.h>
#include <stdint.h>

/* Frees a slave stuck mid-byte (e.g. after a PIC reset). Call once at start. */
void SoftI2C_Recover(void);

/* Register access for 7-bit device address dev; false = no ACK or bus fault */
bool SoftI2C_WriteRegs(uint8_t dev, uint8_t reg, const uint8_t *buf, uint8_t n);
bool SoftI2C_ReadRegs(uint8_t dev, uint8_t reg, uint8_t *buf, uint8_t n);

#endif /* SOFT_I2C_H */
