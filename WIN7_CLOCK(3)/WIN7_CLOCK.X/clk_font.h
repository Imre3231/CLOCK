/*******************************************************************************
 * clk_font.h - 4 bpp anti-aliased proportional fonts (tools/make_font.py)
 *
 * Each glyph stores only its ink box: ink_w pixels wide, height rows, starting
 * ink_x pixels right of the pen. A row is (ink_w + 1) / 2 bytes, 4 bits of
 * coverage per pixel, high nibble = left pixel, 15 = full foreground.
 ******************************************************************************/

#ifndef CLK_FONT_H
#define CLK_FONT_H

#include <stdint.h>

typedef struct
{
    uint16_t offset;            /* first byte of the glyph in data */
    uint8_t  advance;           /* pen advance, pixels */
    int8_t   ink_x;             /* ink box left edge relative to the pen */
    uint8_t  ink_w;             /* ink box width, 0 = blank */
} CLK_GLYPH;

typedef struct
{
    uint8_t          height;    /* rows per glyph */
    uint8_t          baseline;  /* rows from the cell top to the baseline */
    uint8_t          first;     /* first character in the table */
    uint8_t          last;      /* last character in the table */
    const CLK_GLYPH *glyph;
    const uint8_t   *data;
} CLK_FONT;

extern const CLK_FONT clk_font_small;      /* Open Sans 12 px */
extern const CLK_FONT clk_font_medium;     /* Open Sans 17 px */
extern const CLK_FONT clk_font_bold;       /* Open Sans SemiBold 17 px */
extern const CLK_FONT clk_font_large;      /* Open Sans SemiBold 56 px, '0'..':' only */

#endif /* CLK_FONT_H */
