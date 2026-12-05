/*******************************************************************************
 * clock_link.h - PIC32 -> FPGA clock module: MODE_VGA and time packets
 *
 * One 17-byte packet per second as SPI1 stream bytes (no MEMWR):
 *
 *   Byte   Field     Value
 *   0..3   sync      A5 5A C3 3C
 *   4      flags     bit0 RUN     1 = draw the clock, 0 = stop writing the frame buffer
 *                    bit1 WIDE    1 = 16:9 monitor, squeeze x by 3/4
 *                    bit2 H12     1 = readout "8:38:02 AM", 0 = "08:38:02"
 *                    bit3 MONDAY  1 = weekday header starts with Monday
 *   5      hour      0..23
 *   6      minute    0..59
 *   7      second    0..59
 *   8      day       1..31
 *   9      month     1..12
 *   10     year      0..99 = 2000..2099
 *   11     weekday   0..6, 0 = Sunday
 *   12     lead      previous-month days before day 1 in the 6 x 7 grid (0..7)
 *   13     mdays     days in this month (28..31)
 *   14     pdays     days in the previous month (28..31)
 *   15     seq       increments with every packet
 *   16     check     bytes 4..16 sum to 0 (mod 256)
 ******************************************************************************/

#ifndef CLOCK_LINK_H
#define CLOCK_LINK_H

#include "clock_types.h"

#define CLK_PKT_LEN             17
#define CLK_PKT_FLAG_RUN        0x01u
#define CLK_PKT_FLAG_WIDE       0x02u
#define CLK_PKT_FLAG_H12        0x04u
#define CLK_PKT_FLAG_MONDAY     0x08u

typedef enum
{
    CLK_SCREEN_320,             /* PIC text screen, 320 x 240 RGB565 */
    CLK_SCREEN_640              /* FPGA clock, 640 x 480 RGB888 */
} CLK_SCREEN;

void ClkLink_Screen(CLK_SCREEN screen);

/* Builds a packet into p[CLK_PKT_LEN] */
void ClkLink_Build(uint8_t *p, const CLK_DATETIME *t, const CLK_SETTINGS *s, bool run);

/* Builds and sends a packet; false if DREQ stayed low and it was dropped */
bool ClkLink_Send(const CLK_DATETIME *t, const CLK_SETTINGS *s, bool run);

#endif /* CLOCK_LINK_H */
