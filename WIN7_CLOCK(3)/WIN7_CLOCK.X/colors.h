/*******************************************************************************
 * colors.h - RGB565 colours (red 5 bits | green 6 bits | blue 5 bits)
 ******************************************************************************/

#ifndef COLORS_H
#define COLORS_H

#include <stdint.h>

/* RGB565 from 8-bit red, green and blue (0-255) */
#define RGB565(r, g, b)  ((uint16_t)((((r) & 0xF8u) << 8) | (((g) & 0xFCu) << 3) | ((b) >> 3)))

/*                          RGB565       approx. R, G, B */
#define COLOR_BLACK         0x0000u   /*   0,   0,   0 */
#define COLOR_WHITE         0xFFFFu   /* 255, 255, 255 */
#define COLOR_RED           0xF800u   /* 255,   0,   0 */
#define COLOR_GREEN         0x07E0u   /*   0, 255,   0 */
#define COLOR_BLUE          0x001Fu   /*   0,   0, 255 */
#define COLOR_CYAN          0x07FFu   /*   0, 255, 255 */
#define COLOR_MAGENTA       0xF81Fu   /* 255,   0, 255 */
#define COLOR_YELLOW        0xFFE0u   /* 255, 255,   0 */
#define COLOR_ORANGE        0xFC08u   /* 255, 130,  66 */
#define COLOR_PURPLE        0x8010u   /* 132,   0, 132 */
#define COLOR_NAVY          0x0010u   /*   0,   0, 132 */
#define COLOR_GREY          0xF7DEu   /* 247, 251, 247 */
#define COLOR_GREY2         0x8430u   /* 132, 134, 132 */
#define COLOR_LIGHT_GREY    0xC618u   /* 197, 194, 197 */
#define COLOR_DARK_GREY     0x8410u   /* 132, 130, 132 */
#define COLOR_GREY_BLUE     0x5458u   /*  82, 138, 197 */
#define COLOR_DARK_BLUE     0x01CFu   /*   0,  57, 123 */
#define COLOR_LIGHT_BLUE    0x051Fu   /*   0, 162, 255 */
#define COLOR_LIGHT_BLUE2   0x7D7Cu   /* 123, 174, 230 */

#endif /* COLORS_H */
