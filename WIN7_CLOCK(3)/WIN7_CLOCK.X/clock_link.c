/*******************************************************************************
 * clock_link.c - PIC32 -> FPGA clock module: MODE_VGA and time packets
 ******************************************************************************/

#include "board.h"
#include "delay.h"
#include "spi.h"
#include "clock_config.h"
#include "clk_calendar.h"
#include "clock_link.h"

static const uint8_t sync[4] = { 0xA5, 0x5A, 0xC3, 0x3C };
static uint8_t       seq;

void ClkLink_Screen(CLK_SCREEN screen)
{
    if (screen == CLK_SCREEN_640)
    {
        MODE_VGA_HIGH();
    }
    else
    {
        MODE_VGA_LOW();
    }
}

void ClkLink_Build(uint8_t *p, const CLK_DATETIME *t, const CLK_SETTINGS *s, bool run)
{
    uint8_t prev_month = (uint8_t)(t->month == 1u ? 12u : t->month - 1u);
    uint8_t prev_year  = (uint8_t)(t->month == 1u ? (t->year + 99u) % 100u : t->year);
    uint8_t week_start = s->monday ? 1u : 0u;
    uint8_t lead       = (uint8_t)((Cal_Weekday(t->year, t->month, 1) + 7u - week_start) % 7u);
    uint8_t sum        = 0;
    uint8_t i;

#if CLK_CAL_FULL_LEAD_ROW
    if (lead == 0u)
    {
        lead = 7;
    }
#endif
    for (i = 0; i < 4u; i++)
    {
        p[i] = sync[i];
    }
    p[4]  = (uint8_t)((run ? CLK_PKT_FLAG_RUN : 0u) | (s->wide ? CLK_PKT_FLAG_WIDE : 0u) |
                      (s->hour12 ? CLK_PKT_FLAG_H12 : 0u) | (s->monday ? CLK_PKT_FLAG_MONDAY : 0u));
    p[5]  = t->hour;
    p[6]  = t->minute;
    p[7]  = t->second;
    p[8]  = t->day;
    p[9]  = t->month;
    p[10] = t->year;
    p[11] = Cal_Weekday(t->year, t->month, t->day);
    p[12] = lead;
    p[13] = Cal_DaysInMonth(t->year, t->month);
    p[14] = Cal_DaysInMonth(prev_year, prev_month);
    p[15] = seq++;
    for (i = 4; i < CLK_PKT_LEN - 1; i++)
    {
        sum = (uint8_t)(sum + p[i]);
    }
    p[16] = (uint8_t)(0u - sum);
}

bool ClkLink_Send(const CLK_DATETIME *t, const CLK_SETTINGS *s, bool run)
{
    uint8_t  p[CLK_PKT_LEN];
    uint32_t start = Delay_GetMs();
    uint8_t  i;

    while (!DREQ_IN())
    {
        if (Delay_GetMs() - start >= CLK_DREQ_TIMEOUT_MS)
        {
            return false;
        }
    }
    ClkLink_Build(p, t, s, run);
    for (i = 0; i < CLK_PKT_LEN; i++)
    {
        SPI1_Transfer(p[i]);
    }
    return true;
}
