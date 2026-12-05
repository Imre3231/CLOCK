/*******************************************************************************
 * clk_calendar.c - Gregorian date helpers for 2000..2099
 ******************************************************************************/

#include "clk_calendar.h"

static const char *const weekday_name[7] =
{
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static const char *const month_name[12] =
{
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

uint8_t Cal_DaysInMonth(uint8_t year, uint8_t month)
{
    static const uint8_t days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month == 2u && (year & 3u) == 0u)   /* every 4th year is leap in 2000..2099 */
    {
        return 29;
    }
    return days[(month + 11u) % 12u];
}

/* Sakamoto's method */
uint8_t Cal_Weekday(uint8_t year, uint8_t month, uint8_t day)
{
    static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    uint32_t y = 2000u + year - (month < 3u ? 1u : 0u);

    return (uint8_t)((y + y / 4u - y / 100u + y / 400u + t[(month + 11u) % 12u] + day) % 7u);
}

bool Cal_IsValid(const CLK_DATETIME *t)
{
    return t->year < 100u && t->month >= 1u && t->month <= 12u &&
           t->day >= 1u && t->day <= Cal_DaysInMonth(t->year, t->month) &&
           t->hour < 24u && t->minute < 60u && t->second < 60u;
}

void Cal_ClampDay(CLK_DATETIME *t)
{
    uint8_t last = Cal_DaysInMonth(t->year, t->month);

    if (t->day > last)
    {
        t->day = last;
    }
}

void Cal_AddSecond(CLK_DATETIME *t)
{
    if (++t->second < 60u) return;
    t->second = 0;
    if (++t->minute < 60u) return;
    t->minute = 0;
    if (++t->hour < 24u) return;
    t->hour = 0;
    if (++t->day <= Cal_DaysInMonth(t->year, t->month)) return;
    t->day = 1;
    if (++t->month <= 12u) return;
    t->month = 1;
    t->year  = (uint8_t)((t->year + 1u) % 100u);
}

const char *Cal_WeekdayName(uint8_t weekday)
{
    return weekday_name[weekday % 7u];
}

const char *Cal_MonthName(uint8_t month)
{
    return month_name[(month + 11u) % 12u];
}
