/*******************************************************************************
 * fpga_vga.h - PIC32MZ -> FPGA frame-buffer link, 320 x 240, 16-bit colour
 *
 * HOW THE DISPLAY WORKS
 *
 * The picture lives in the FPGA's frame buffer. The FPGA reads that memory
 * out to the monitor by itself, all the time; the PIC never generates video
 * timing, it only writes pixels into the memory. A written pixel appears on
 * the next refresh. There is no vsync signal, so a change can show up part
 * way down a frame.
 *
 *     PIC32MZ                          FPGA
 *     SCK1     RD1  --------------->   SPI receiver --+
 *     SDO1     RD3  --------------->                  +--> frame buffer --> monitor
 *     MEMWR    RA0  --------------->   write strobe --+
 *     MODE_VGA RG15 --------------->   0 = 320 x 240, 16-bit colour
 *
 * Memory layout: one 16-bit word per pixel, row after row.
 *
 *     address = y * 320 + x                 x = 0..319, y = 0..239
 *
 *                x = 0      x = 1             x = 319
 *     y = 0     [    0 ]   [    1 ]   ...   [   319 ]
 *     y = 1     [  320 ]   [  321 ]   ...   [   639 ]
 *       ...
 *     y = 239   [76480 ]   [76481 ]   ...   [ 76799 ]
 *
 * Pixel colour, RGB565:
 *
 *     bit  15 ......... 11  10 .......... 5  4 ........... 0
 *          red (5 bits)     green (6 bits)   blue (5 bits)
 *
 * Writing one pixel: 5 bytes on SPI1, most significant bit first, then a
 * pulse on MEMWR:
 *
 *     byte 1      byte 2      byte 3      byte 4      byte 5
 *     A[23:16]    A[15:8]     A[7:0]      C[15:8]     C[7:0]
 *     \______ address (24 bits) _____/    \_ colour (16) _/
 *
 *     SCK    __|^|_|^|_ ..... _|^|_|^|_______________________
 *     SDO    ==X A23 X A22 X ... X C1 X C0 X==================
 *     MEMWR  _____________________________/^^^^^^^^\__________
 *                                          VGA_STROBE_NS
 *
 * SPI mode 0: SCK idles low, the PIC changes SDO on the falling edge and the
 * FPGA samples it on the rising edge. There is no chip select. The MEMWR
 * pulse ends the packet and makes the FPGA write the colour to the address
 * it has just received.
 *
 * Speed (estimate): the 40 bits take 0.8 us at 50 MHz; with byte handling and
 * the MEMWR pulse a pixel takes roughly 1.5 us, so a full-screen fill takes
 * about 0.1 s.
 ******************************************************************************/

#ifndef FPGA_VGA_H
#define FPGA_VGA_H

#include <stdint.h>

#define VGA_WIDTH           320
#define VGA_HEIGHT          240
#define VGA_PIXELS          (VGA_WIDTH * VGA_HEIGHT)    /* 76 800 */

/* Frame-buffer address of pixel (x, y) */
#define VGA_ADDRESS(x, y)   ((uint32_t)(y) * VGA_WIDTH + (uint32_t)(x))

/* Link timing - lower the clock or lengthen the pulses if pixels go missing */
#define VGA_SPI_CLOCK_HZ    50000000UL  /* SPI1 clock                             */
#define VGA_STROBE_NS       100u        /* MEMWR high time                        */
#define VGA_RECOVERY_NS     100u        /* MEMWR low time before the next packet  */
#define VGA_STARTUP_MS      1000u       /* FPGA configuration time after power-up */

/* Select the 320 x 240 x 16-bit mode, wait VGA_STARTUP_MS for the FPGA and
 * start SPI1. Call after Board_Init(). */
void VGA_Init(void);

/* Write one pixel. Addresses outside the frame buffer are ignored. */
void VGA_WritePixel(uint32_t address, uint16_t color);

/* Write 'count' consecutive pixels starting at 'address'. */
void VGA_Fill(uint32_t address, uint32_t count, uint16_t color);

#endif /* FPGA_VGA_H */
