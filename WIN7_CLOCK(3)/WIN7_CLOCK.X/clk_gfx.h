/*******************************************************************************
 * clk_gfx.h - fills and anti-aliased text on the 320 x 240 RGB565 screen
 *
 * Every function paints its whole box, each pixel once, so redrawing a field
 * replaces the old content without flicker. Boxes are clipped to the screen.
 ******************************************************************************/

#ifndef CLK_GFX_H
#define CLK_GFX_H

#include <stdint.h>
#include "clk_font.h"

typedef enum
{
    CLK_ALIGN_LEFT,
    CLK_ALIGN_CENTER,
    CLK_ALIGN_RIGHT
} CLK_ALIGN;

void ClkGfx_Fill(int x, int y, int w, int h, uint16_t color);
void ClkGfx_FillGradient(int x, int y, int w, int h, uint16_t top, uint16_t bottom);
void ClkGfx_Frame(int x, int y, int w, int h, uint16_t color);
int  ClkGfx_TextWidth(const CLK_FONT *f, const char *s);

/* Fills the box with bg and draws s in it, vertically centred */
void ClkGfx_Text(int x, int y, int w, int h, const CLK_FONT *f, const char *s,
                 uint16_t fg, uint16_t bg, CLK_ALIGN align);

/* Same on a vertical gradient (top row = top, bottom row = bottom) */
void ClkGfx_TextOnGradient(int x, int y, int w, int h, const CLK_FONT *f, const char *s,
                           uint16_t fg, uint16_t top, uint16_t bottom, CLK_ALIGN align);

#endif /* CLK_GFX_H */
