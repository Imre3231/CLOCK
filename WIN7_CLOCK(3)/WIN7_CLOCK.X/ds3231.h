/*******************************************************************************
 * ds3231.h - DS3231 RTC on the soft I2C bus (address 0x68)
 *
 * The clock settings live in the unused alarm 2 registers 0x0B-0x0D (magic,
 * flags, inverted flags), battery backed. Alarm interrupts stay disabled.
 ******************************************************************************/

#ifndef DS3231_H
#define DS3231_H

#include "clock_types.h"

bool DS3231_Init(void);                         /* false: no ACK */
bool DS3231_ReadTime(CLK_DATETIME *t);          /* false: bus error or invalid time */
bool DS3231_SetTime(const CLK_DATETIME *t);     /* also clears the oscillator-stop flag */
bool DS3231_TimeLost(bool *lost);               /* oscillator stopped since the last set */
bool DS3231_LoadSettings(CLK_SETTINGS *s);      /* defaults if nothing valid is stored */
bool DS3231_SaveSettings(const CLK_SETTINGS *s);

#endif /* DS3231_H */
