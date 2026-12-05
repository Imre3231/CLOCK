/*******************************************************************************
 * delay.h - busy-wait delays and time stamps from the core timer
 *
 * The CP0 Count register counts at 100 MHz (10 ns per tick) and wraps every
 * 42.9 s. The functions handle the wrap: Delay_Ticks() for waits up to 42 s,
 * Delay_Until() for deadlines up to 21 s ahead. Delay_GetMs() keeps counting
 * across wraps if it is called at least every 40 s.
 ******************************************************************************/

#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>
#include "system.h"

#define TICKS_PER_US    (CORE_TIMER_HZ / 1000000UL)     /* 100     */
#define TICKS_PER_MS    (CORE_TIMER_HZ / 1000UL)        /* 100 000 */

uint32_t Delay_GetTicks(void);              /* current tick count               */
void     Delay_Ticks(uint32_t ticks);       /* wait 'ticks' x 10 ns             */
void     Delay_us(uint32_t us);             /* up to 40 000 000 us              */
void     Delay_ms(uint32_t ms);
void     Delay_Until(uint32_t deadline);    /* wait until the tick count passes */
uint32_t Delay_GetMs(void);                 /* milliseconds since start-up      */

#endif /* DELAY_H */
