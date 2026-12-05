/*******************************************************************************
 * system.h - clock frequencies and core start-up
 ******************************************************************************/

#ifndef SYSTEM_H
#define SYSTEM_H

/* Clock tree: SYSCLK from config_bits.c, peripheral buses at their reset
 * divider (/2). */
#define SYS_CLK_HZ      200000000UL         /* CPU clock                        */
#define PBCLK2_HZ       (SYS_CLK_HZ / 2u)   /* 100 MHz, clocks SPI1 and SPI2    */
#define CORE_TIMER_HZ   (SYS_CLK_HZ / 2u)   /* 100 MHz, CP0 Count register      */

/* Flash wait states and prefetch for 200 MHz. Call first in main(). */
void System_Init(void);

#endif /* SYSTEM_H */
