/*******************************************************************************
 * config_bits.c - PIC32MZ2048EFH144 configuration bits
 *
 * System clock: 24 MHz external oscillator (EC, OSC1) -> system PLL -> 200 MHz
 *     24 MHz / 3 (FPLLIDIV) x 50 (FPLLMULT) / 2 (FPLLODIV) = 200 MHz
 *     PLL input 8 MHz (range 5-10 MHz), VCO 400 MHz (allowed 350-700 MHz)
 *
 * Keep all #pragma config lines in this one file.
 ******************************************************************************/

#include <xc.h>

/* DEVCFG3 */
#pragma config USERID    = 0xFFFF
#pragma config FMIIEN    = ON               /* Ethernet MII (unused)            */
#pragma config FETHIO    = ON               /* default Ethernet pins (unused)   */
#pragma config PGL1WAY   = ON
#pragma config PMDL1WAY  = ON
#pragma config IOL1WAY   = ON               /* PPS lock can be set only once    */
#pragma config FUSBIDIO  = ON

/* DEVCFG2 - system PLL */
#pragma config FPLLICLK  = PLL_POSC         /* PLL input: 24 MHz oscillator     */
#pragma config FPLLIDIV  = DIV_3            /* 8 MHz into the PLL               */
#pragma config FPLLRNG   = RANGE_5_10_MHZ
#pragma config FPLLMULT  = MUL_50           /* VCO 400 MHz                      */
#pragma config FPLLODIV  = DIV_2            /* SYSCLK 200 MHz                   */
#pragma config UPLLFSEL  = FREQ_24MHZ       /* USB PLL reference (unused)       */

/* DEVCFG1 - oscillators, watchdog */
#pragma config FNOSC     = SPLL             /* run from the system PLL          */
#pragma config DMTINTV   = WIN_127_128
#pragma config FSOSCEN   = ON
#pragma config IESO      = ON
#pragma config POSCMOD   = EC               /* external clock on OSC1           */
#pragma config OSCIOFNC  = OFF
#pragma config FCKSM     = CSECME
#pragma config WDTPS     = PS1048576
#pragma config WDTSPGM   = STOP
#pragma config WINDIS    = NORMAL
#pragma config FWDTEN    = OFF              /* watchdog off                     */
#pragma config FWDTWINSZ = WINSZ_25
#pragma config DMTCNT    = DMT31
#pragma config FDMTEN    = OFF              /* deadman timer off                */

/* DEVCFG0 - debug, flash */
#pragma config DEBUG     = OFF
#pragma config JTAGEN    = OFF              /* JTAG off, pins free for I/O      */
#pragma config ICESEL    = ICS_PGx1         /* PICkit on PGEC1/PGED1            */
#pragma config TRCEN     = ON
#pragma config BOOTISA   = MIPS32
#pragma config FECCCON   = OFF_UNLOCKED
#pragma config FSLEEP    = OFF
#pragma config DBGPER    = PG_ALL
#pragma config SMCLR     = MCLR_NORM
#pragma config SOSCGAIN  = GAIN_2X
#pragma config SOSCBOOST = ON
#pragma config POSCGAIN  = GAIN_2X
#pragma config POSCBOOST = ON
#pragma config EJTAGBEN  = NORMAL

/* DEVCP0 */
#pragma config CP        = OFF

/* SEQ3 */
#pragma config TSEQ      = 0xFFFF
#pragma config CSEQ      = 0xFFFF
