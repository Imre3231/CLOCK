/*******************************************************************************
 * clk_calendar.h - Gregorian date helpers for 2000..2099
 ******************************************************************************/

#ifndef CLK_CALENDAR_H
#define CLK_CALENDAR_H

#include "clock_types.h"

uint8_t     Cal_DaysInMonth(uint8_t year, uint8_t month);
uint8_t     Cal_Weekday(uint8_t year, uint8_t month, uint8_t day);    /* 0 = Sunday */
bool        Cal_IsValid(const CLK_DATETIME *t);
void        Cal_ClampDay(CLK_DATETIME *t);                            /* after a month/year change */
void        Cal_AddSecond(CLK_DATETIME *t);
const char *Cal_WeekdayName(uint8_t weekday);
const char *Cal_MonthName(uint8_t month);

#endif /* CLK_CALENDAR_H */
