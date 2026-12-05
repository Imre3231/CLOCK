/*******************************************************************************
 * clock_types.h - data shared by the clock modules
 ******************************************************************************/

#ifndef CLOCK_TYPES_H
#define CLOCK_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint8_t year;               /* 0..99 = 2000..2099 */
    uint8_t month;              /* 1..12 */
    uint8_t day;                /* 1..31 */
    uint8_t hour;               /* 0..23 */
    uint8_t minute;             /* 0..59 */
    uint8_t second;             /* 0..59 */
} CLK_DATETIME;

typedef struct
{
    bool wide;                  /* 16:9 monitor: the FPGA squeezes its 640 x 480 image */
    bool hour12;                /* 12-hour digital readout with AM/PM */
    bool monday;                /* calendar weeks start on Monday */
} CLK_SETTINGS;

#endif /* CLOCK_TYPES_H */
