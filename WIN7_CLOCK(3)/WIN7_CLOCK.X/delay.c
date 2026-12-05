/*******************************************************************************
 * delay.c - busy-wait delays and time stamps from the core timer
 ******************************************************************************/

#include <xc.h>
#include "delay.h"

uint32_t Delay_GetTicks(void)
{
    return _CP0_GET_COUNT();
}

void Delay_Ticks(uint32_t ticks)
{
    uint32_t start = _CP0_GET_COUNT();

    while ((uint32_t)(_CP0_GET_COUNT() - start) < ticks)
    {
    }
}

void Delay_us(uint32_t us)
{
    Delay_Ticks(us * TICKS_PER_US);
}

void Delay_ms(uint32_t ms)
{
    while (ms--)
    {
        Delay_Ticks(TICKS_PER_MS);
    }
}

void Delay_Until(uint32_t deadline)
{
    while ((int32_t)(_CP0_GET_COUNT() - deadline) < 0)
    {
    }
}

uint32_t Delay_GetMs(void)
{
    static uint32_t last, rest, ms;
    uint32_t now = _CP0_GET_COUNT();

    rest += now - last;
    last  = now;
    ms   += rest / TICKS_PER_MS;
    rest %= TICKS_PER_MS;
    return ms;
}
