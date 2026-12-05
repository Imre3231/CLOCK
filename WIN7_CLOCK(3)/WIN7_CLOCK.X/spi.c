/*******************************************************************************
 * spi.c - SPI1 and SPI2 master drivers (polled, 8-bit, mode 0)
 ******************************************************************************/

#include <xc.h>
#include "system.h"
#include "spi.h"

#define SPI_BRG_MAX     0x1FFFu         /* SPIxBRG is 13 bits wide */

/* BRG value for the fastest SCK that does not exceed sck_hz */
static uint32_t SPI_BrgFor(uint32_t sck_hz)
{
    uint32_t div;

    if (sck_hz == 0u)
    {
        return SPI_BRG_MAX;
    }
    div = (PBCLK2_HZ + 2u * sck_hz - 1u) / (2u * sck_hz);   /* round up */
    if (div > 0u)
    {
        div--;
    }
    return (div > SPI_BRG_MAX) ? SPI_BRG_MAX : div;
}

/* ---------------------------------------------------------------------------
 * SPI1 - FPGA link
 * ------------------------------------------------------------------------- */

void SPI1_Init(uint32_t sck_hz)
{
    SPI1CON  = 0;                   /* off; 8-bit, standard buffer, PBCLK2      */
    SPI1CON2 = 0;
    (void)SPI1BUF;                  /* empty the receive buffer                 */
    SPI1STATbits.SPIROV = 0;
    SPI1BRG = SPI_BrgFor(sck_hz);

    SPI1CON2bits.IGNROV = 1;        /* missed reads do not stop the transmitter */
    SPI1CONbits.MSTEN   = 1;        /* master                                   */
    SPI1CONbits.CKP     = 0;        /* SCK idles low                            */
    SPI1CONbits.CKE     = 1;        /* SDO changes on the falling SCK edge      */
    SPI1CONbits.SMP     = 0;        /* SDI sampled in the middle of the bit     */
    SPI1CONbits.ON      = 1;
}

uint8_t SPI1_Transfer(uint8_t data)
{
    SPI1BUF = data;
    while (!SPI1STATbits.SPIRBF)    /* set when all 8 bits are shifted         */
    {
    }
    return (uint8_t)SPI1BUF;
}

/* ---------------------------------------------------------------------------
 * SPI2 - general purpose
 * ------------------------------------------------------------------------- */

void SPI2_Init(uint32_t sck_hz)
{
    SPI2CON  = 0;
    SPI2CON2 = 0;
    (void)SPI2BUF;
    SPI2STATbits.SPIROV = 0;
    SPI2BRG = SPI_BrgFor(sck_hz);

    SPI2CONbits.MSTEN = 1;
    SPI2CONbits.CKP   = 0;
    SPI2CONbits.CKE   = 1;
    SPI2CONbits.SMP   = 0;
    SPI2CONbits.ON    = 1;
}

uint8_t SPI2_Transfer(uint8_t data)
{
    SPI2BUF = data;
    while (!SPI2STATbits.SPIRBF)
    {
    }
    return (uint8_t)SPI2BUF;
}

uint8_t SPI2_Read(void)
{
    return SPI2_Transfer(0xFF);
}
