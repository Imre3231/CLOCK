/*******************************************************************************
 * fpga_vga.c - PIC32MZ -> FPGA frame-buffer link (protocol in fpga_vga.h)
 ******************************************************************************/

#include "board.h"
#include "delay.h"
#include "spi.h"
#include "fpga_vga.h"

#define NS_TO_TICKS(ns)     (((ns) * TICKS_PER_US + 999u) / 1000u)  /* round up */

void VGA_Init(void)
{
    MEMWR_LOW();
    MODE_VGA_LOW();                         /* 320 x 240, RGB565             */
    Delay_ms(VGA_STARTUP_MS);               /* pixels sent earlier are lost  */
    SPI1_Init(VGA_SPI_CLOCK_HZ);
}

void VGA_WritePixel(uint32_t address, uint16_t color)
{
    if (address >= (uint32_t)VGA_PIXELS)
    {
        return;
    }

    SPI1_Transfer((uint8_t)(address >> 16));
    SPI1_Transfer((uint8_t)(address >> 8));
    SPI1_Transfer((uint8_t)address);
    SPI1_Transfer((uint8_t)(color >> 8));
    SPI1_Transfer((uint8_t)color);

    MEMWR_HIGH();                           /* FPGA stores the pixel */
    Delay_Ticks(NS_TO_TICKS(VGA_STROBE_NS));
    MEMWR_LOW();
    Delay_Ticks(NS_TO_TICKS(VGA_RECOVERY_NS));
}

void VGA_Fill(uint32_t address, uint32_t count, uint16_t color)
{
    while (count--)
    {
        VGA_WritePixel(address++, color);
    }
}
