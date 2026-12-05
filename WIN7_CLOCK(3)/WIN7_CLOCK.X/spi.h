/*******************************************************************************
 * spi.h - SPI1 and SPI2 master drivers (polled, 8-bit)
 *
 *   SPI1  link to the FPGA frame buffer (used by fpga_vga.c)
 *   SPI2  general-purpose port, e.g. SD card (not used by this demo)
 *
 * Both use SPI mode 0, MSB first: SCK idles low, the PIC changes SDO on the
 * falling edge, the receiver samples on the rising edge.
 * SCK = PBCLK2 / (2 x (BRG + 1)); with PBCLK2 = 100 MHz the maximum is 50 MHz.
 * Pins and PPS are set in Board_Init().
 ******************************************************************************/

#ifndef SPI_H
#define SPI_H

#include <stdint.h>

/* Start the port. SCK is the fastest rate not above sck_hz. */
void    SPI1_Init(uint32_t sck_hz);
void    SPI2_Init(uint32_t sck_hz);

/* Send one byte and return the byte received at the same time. */
uint8_t SPI1_Transfer(uint8_t data);
uint8_t SPI2_Transfer(uint8_t data);

/* Receive one byte (sends 0xFF). */
uint8_t SPI2_Read(void);

#endif /* SPI_H */
