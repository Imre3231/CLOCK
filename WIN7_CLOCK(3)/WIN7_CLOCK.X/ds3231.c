/*******************************************************************************
 * ds3231.c - DS3231 RTC on the soft I2C bus (address 0x68)
 ******************************************************************************/

#include "clock_config.h"
#include "clk_calendar.h"
#include "soft_i2c.h"
#include "ds3231.h"

#define DS3231_ADDR     0x68u
#define REG_TIME        0x00u   /* seconds .. year, 7 registers */
#define REG_ALARM2      0x0Bu   /* 3 registers, reused for the settings */
#define REG_CONTROL     0x0Eu
#define REG_STATUS      0x0Fu

#define CONTROL_INIT    0x1Cu   /* oscillator on, INTCN = 1, alarm interrupts off */
#define STATUS_OSF      0x80u   /* oscillator stopped: time is not valid */
#define STATUS_EN32K    0x08u

#define SET_MAGIC       0xC8u
#define SET_MAGIC_V1    0xC7u   /* saved by the first build, when Sunday was the default */
#define SET_WIDE        0x01u
#define SET_HOUR12      0x02u
#define SET_MONDAY      0x04u

static uint8_t bcd2bin(uint8_t b) { return (uint8_t)((b >> 4) * 10u + (b & 0x0Fu)); }
static uint8_t bin2bcd(uint8_t v) { return (uint8_t)(((v / 10u) << 4) | (v % 10u)); }

bool DS3231_Init(void)
{
    uint8_t control = CONTROL_INIT;

    return SoftI2C_WriteRegs(DS3231_ADDR, REG_CONTROL, &control, 1);
}

bool DS3231_ReadTime(CLK_DATETIME *t)
{
    uint8_t r[7];

    if (!SoftI2C_ReadRegs(DS3231_ADDR, REG_TIME, r, 7))
    {
        return false;
    }
    t->second = bcd2bin(r[0] & 0x7Fu);
    t->minute = bcd2bin(r[1] & 0x7Fu);
    if (r[2] & 0x40u)                           /* 12-hour mode, set by other software */
    {
        t->hour = (uint8_t)(bcd2bin(r[2] & 0x1Fu) % 12u + ((r[2] & 0x20u) ? 12u : 0u));
    }
    else
    {
        t->hour = bcd2bin(r[2] & 0x3Fu);
    }
    t->day   = bcd2bin(r[4] & 0x3Fu);
    t->month = bcd2bin(r[5] & 0x1Fu);           /* century bit ignored */
    t->year  = bcd2bin(r[6]);
    return Cal_IsValid(t);
}

bool DS3231_SetTime(const CLK_DATETIME *t)
{
    uint8_t r[7];
    uint8_t status;

    r[0] = bin2bcd(t->second);
    r[1] = bin2bcd(t->minute);
    r[2] = bin2bcd(t->hour);                    /* 24-hour mode */
    r[3] = (uint8_t)(Cal_Weekday(t->year, t->month, t->day) + 1u);   /* 1 = Sunday */
    r[4] = bin2bcd(t->day);
    r[5] = bin2bcd(t->month);
    r[6] = bin2bcd(t->year);

    if (!SoftI2C_WriteRegs(DS3231_ADDR, REG_TIME, r, 7) ||
        !SoftI2C_ReadRegs(DS3231_ADDR, REG_STATUS, &status, 1))
    {
        return false;
    }
    status &= STATUS_EN32K;                     /* clear OSF and the alarm flags */
    return SoftI2C_WriteRegs(DS3231_ADDR, REG_STATUS, &status, 1);
}

bool DS3231_TimeLost(bool *lost)
{
    uint8_t status;

    if (!SoftI2C_ReadRegs(DS3231_ADDR, REG_STATUS, &status, 1))
    {
        return false;
    }
    *lost = (status & STATUS_OSF) != 0u;
    return true;
}

bool DS3231_LoadSettings(CLK_SETTINGS *s)
{
    uint8_t r[3];

    s->wide   = CLK_DEFAULT_WIDE != 0;
    s->hour12 = CLK_DEFAULT_HOUR12 != 0;
    s->monday = CLK_DEFAULT_MONDAY != 0;

    if (!SoftI2C_ReadRegs(DS3231_ADDR, REG_ALARM2, r, 3))
    {
        return false;
    }
    if ((r[0] == SET_MAGIC || r[0] == SET_MAGIC_V1) && r[2] == (uint8_t)~r[1])
    {
        s->wide   = (r[1] & SET_WIDE) != 0u;
        s->hour12 = (r[1] & SET_HOUR12) != 0u;
        if (r[0] == SET_MAGIC)          /* first build's settings: the week start stays Monday */
        {
            s->monday = (r[1] & SET_MONDAY) != 0u;
        }
    }
    return true;
}

bool DS3231_SaveSettings(const CLK_SETTINGS *s)
{
    uint8_t r[3];

    r[0] = SET_MAGIC;
    r[1] = (uint8_t)((s->wide ? SET_WIDE : 0u) | (s->hour12 ? SET_HOUR12 : 0u) |
                     (s->monday ? SET_MONDAY : 0u));
    r[2] = (uint8_t)~r[1];
    return SoftI2C_WriteRegs(DS3231_ADDR, REG_ALARM2, r, 3);
}
