/*******************************************************************************
 * board.c - pin set-up (see the pin map in board.h)
 ******************************************************************************/

#include <xc.h>
#include "board.h"

/* Pin masks per port */
#define PA_MEMWR        (1u << 0)
#define PA_UP_DOWN      ((1u << 2) | (1u << 3))
#define PA_ENTER        (1u << 4)
#define PD_SCK1         (1u << 1)
#define PD_SDI1         (1u << 2)
#define PD_SDO1         (1u << 3)
#define PE_DREQ         (1u << 5)
#define PE_I2C          ((1u << 6) | (1u << 7))
#define PG_SCK2         (1u << 6)
#define PG_SDI2         (1u << 7)
#define PG_SDO2         (1u << 8)
#define PG_MODE_VGA     (1u << 15)

void Board_Init(void)
{
    /* Digital mode for the analog-capable pins in use */
    ANSELACLR = PA_MEMWR | PA_UP_DOWN | PA_ENTER;
    ANSELECLR = PE_DREQ | PE_I2C;
    ANSELGCLR = PG_SCK2 | PG_SDI2 | PG_SDO2 | PG_MODE_VGA;

    /* Output levels before the drivers are switched on: all low
     * (MEMWR idle, MODE_VGA = 320 x 240 mode, I2C lines low when driven) */
    LATACLR = PA_MEMWR;
    LATDCLR = PD_SCK1 | PD_SDO1;
    LATECLR = PE_I2C;
    LATGCLR = PG_SCK2 | PG_SDO2 | PG_MODE_VGA;

    /* Outputs */
    TRISACLR = PA_MEMWR;
    TRISDCLR = PD_SCK1 | PD_SDO1;
    TRISGCLR = PG_SCK2 | PG_SDO2 | PG_MODE_VGA;

    /* Inputs; the I2C lines start released */
    TRISASET = PA_UP_DOWN | PA_ENTER;
    TRISDSET = PD_SDI1;
    TRISESET = PE_DREQ | PE_I2C;
    TRISGSET = PG_SDI2;

    /* Weak pulls: UP/DOWN switch to 3.3 V, ENTER to GND; I2C pull-up backup */
    CNPDASET = PA_UP_DOWN;
    CNPUASET = PA_ENTER;
    CNPUESET = PE_I2C;

    /* Peripheral Pin Select (writable: IOLOCK is clear after reset) */
    RPD3R = 0b0101;             /* RD3  <- SDO1 */
    SDI1R = 0b0000;             /* SDI1 <- RD2  */
    RPG8R = 0b0110;             /* RG8  <- SDO2 */
    SDI2R = 0b0001;             /* SDI2 <- RG7  */
}
