/*******************************************************************************
 * board.h - pin map of the PIC32MZ2048EFH144 on the FPGA VGA board
 *
 *   Signal     Pin    Dir  Function
 *   ---------  -----  ---  ------------------------------------------------
 *   SCK1       RD1    out  SPI1 clock -> FPGA          (fixed SCK1 pin)
 *   SDO1       RD3    out  SPI1 data  -> FPGA          (PPS: RPD3R = SDO1)
 *   SDI1       RD2    in   SPI1 data  <- FPGA, unused  (PPS: SDI1R = RPD2)
 *   MEMWR      RA0    out  pixel write strobe -> FPGA
 *   MODE_VGA   RG15   out  display mode -> FPGA, 0 = 320 x 240 x 16 bit,
 *                          1 = 640 x 480 x 24 bit (FPGA clock module)
 *   DREQ       RE5    in   data request <- FPGA (stream flow control)
 *   SDA        RE6    i/o  DS3231 I2C data,  open drain, 4.7k pull-up
 *   SCL        RE7    i/o  DS3231 I2C clock, open drain, 4.7k pull-up
 *   BUTTON1-2  RA2-3  in   UP, DOWN: high when pressed (pull-downs on)
 *   BUTTON3    RA4    in   ENTER: low when pressed (pull-up on)
 *   SCK2       RG6    out  SPI2 clock                  (fixed SCK2 pin)
 *   SDO2       RG8    out  SPI2 data out               (PPS: RPG8R = SDO2)
 *   SDI2       RG7    in   SPI2 data in                (PPS: SDI2R = RPG7)
 *
 * All other pins keep their reset state (input).
 ******************************************************************************/

#ifndef BOARD_H
#define BOARD_H

#include <xc.h>

/* Outputs - SET/CLR/INV registers change one pin without read-modify-write */
#define MEMWR_HIGH()        (LATASET = 1u << 0)
#define MEMWR_LOW()         (LATACLR = 1u << 0)

#define MODE_VGA_HIGH()     (LATGSET = 1u << 15)
#define MODE_VGA_LOW()      (LATGCLR = 1u << 15)

/* DS3231 I2C, open drain: LAT stays 0, TRIS = 0 pulls low, TRIS = 1 releases */
#define I2C_SDA_LOW()       (TRISECLR = 1u << 6)
#define I2C_SDA_RELEASE()   (TRISESET = 1u << 6)
#define I2C_SCL_LOW()       (TRISECLR = 1u << 7)
#define I2C_SCL_RELEASE()   (TRISESET = 1u << 7)

/* Inputs */
#define DREQ_IN()           (PORTEbits.RE5)
#define I2C_SDA_IN()        (PORTEbits.RE6)
#define I2C_SCL_IN()        (PORTEbits.RE7)
#define BUTTON1_IN()        (PORTAbits.RA2)     /* UP    */
#define BUTTON2_IN()        (PORTAbits.RA3)     /* DOWN  */
#define BUTTON3_IN()        (PORTAbits.RA4)     /* ENTER */

/* Pressed levels: UP and DOWN switch to 3.3 V, ENTER switches to GND */
#define BUTTON1_PRESSED()   (BUTTON1_IN() == 1u)
#define BUTTON2_PRESSED()   (BUTTON2_IN() == 1u)
#define BUTTON3_PRESSED()   (BUTTON3_IN() == 0u)

/* Pin directions, digital mode, start levels (all outputs low) and PPS. */
void Board_Init(void);

#endif /* BOARD_H */
