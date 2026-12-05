/*******************************************************************************
 * clk_gfx.c - fills and anti-aliased text on the 320 x 240 RGB565 screen
 *
 * Text is composed one row at a time in a coverage line buffer, so ink that
 * overhangs its advance (f, j, J ...) is kept. Each pixel is mapped through a
 * 16-step fg/bg colour ramp and written with VGA_WritePixel().
 ******************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "fpga_vga.h"
#include "clk_gfx.h"

#define R5(c)  (((uint32_t)(c) >> 11) & 0x1Fu)
#define G6(c)  (((uint32_t)(c) >> 5) & 0x3Fu)
#define B5(c)  ((uint32_t)(c) & 0x1Fu)

/* Colour i/n of the way from a to b */
static uint16_t mix(uint16_t a, uint16_t b, uint32_t i, uint32_t n)
{
    uint32_t j = n - i;

    return (uint16_t)((((R5(a) * j + R5(b) * i + n / 2u) / n) << 11) |
                      (((G6(a) * j + G6(b) * i + n / 2u) / n) << 5) |
                      ((B5(a) * j + B5(b) * i + n / 2u) / n));
}

/* Coverage of one glyph row band; box columns c0..c1-1 */
static void compose_row(uint8_t *cov, const CLK_FONT *f, const char *s,
                        int pen, int row, int c0, int c1)
{
    memset(cov, 0, (size_t)(c1 - c0));
    for (; *s; s++)
    {
        uint8_t          ch = (uint8_t)*s;
        const CLK_GLYPH *g;
        const uint8_t   *src;
        int              x, i;

        if (ch < f->first || ch > f->last)
        {
            continue;
        }
        g   = &f->glyph[ch - f->first];
        src = f->data + g->offset + row * ((g->ink_w + 1) >> 1);
        x   = pen + g->ink_x;
        for (i = 0; i < g->ink_w; i++, x++)
        {
            uint8_t a = (i & 1) ? (uint8_t)(src[i >> 1] & 0x0Fu) : (uint8_t)(src[i >> 1] >> 4);

            if (a && x >= c0 && x < c1)
            {
                uint8_t *p = &cov[x - c0];
                *p = (uint8_t)(*p + a > 15 ? 15 : *p + a);
            }
        }
        pen += g->advance;
    }
}

static void draw_box(int x, int y, int w, int h, const CLK_FONT *f, const char *s,
                     uint16_t fg, uint16_t top, uint16_t bottom, CLK_ALIGN align)
{
    static uint8_t cov[VGA_WIDTH];
    uint16_t ramp[16];
    uint16_t ramp_bg = 0;
    bool     ramp_ok = false;
    int      c0 = x < 0 ? -x : 0;
    int      c1 = x + w > VGA_WIDTH ? VGA_WIDTH - x : w;
    int      r0 = y < 0 ? -y : 0;
    int      r1 = y + h > VGA_HEIGHT ? VGA_HEIGHT - y : h;
    int      pen = 0, text_top = 0, text_rows = 0;
    int      r, c;

    if (c0 >= c1 || r0 >= r1)
    {
        return;
    }
    if (f != NULL && s != NULL && *s)
    {
        int tw = ClkGfx_TextWidth(f, s);

        pen       = align == CLK_ALIGN_CENTER ? (w - tw) / 2 : align == CLK_ALIGN_RIGHT ? w - tw : 0;
        text_top  = (h - f->height) / 2;
        text_rows = f->height;
    }

    for (r = r0; r < r1; r++)
    {
        uint16_t bg   = h > 1 ? mix(top, bottom, (uint32_t)r, (uint32_t)(h - 1)) : top;
        int      base = (y + r) * VGA_WIDTH + x;
        int      gr   = r - text_top;

        if (gr < 0 || gr >= text_rows)
        {
            for (c = c0; c < c1; c++)
            {
                VGA_WritePixel((uint32_t)(base + c), bg);
            }
            continue;
        }
        if (!ramp_ok || bg != ramp_bg)
        {
            uint32_t a;

            for (a = 0; a < 16u; a++)
            {
                ramp[a] = mix(bg, fg, a, 15);
            }
            ramp_bg = bg;
            ramp_ok = true;
        }
        compose_row(cov, f, s, pen, gr, c0, c1);
        for (c = c0; c < c1; c++)
        {
            VGA_WritePixel((uint32_t)(base + c), ramp[cov[c - c0]]);
        }
    }
}

int ClkGfx_TextWidth(const CLK_FONT *f, const char *s)
{
    int w = 0;

    for (; *s; s++)
    {
        uint8_t ch = (uint8_t)*s;

        if (ch >= f->first && ch <= f->last)
        {
            w += f->glyph[ch - f->first].advance;
        }
    }
    return w;
}

void ClkGfx_Fill(int x, int y, int w, int h, uint16_t color)
{
    draw_box(x, y, w, h, NULL, NULL, 0, color, color, CLK_ALIGN_LEFT);
}

void ClkGfx_FillGradient(int x, int y, int w, int h, uint16_t top, uint16_t bottom)
{
    draw_box(x, y, w, h, NULL, NULL, 0, top, bottom, CLK_ALIGN_LEFT);
}

void ClkGfx_Frame(int x, int y, int w, int h, uint16_t color)
{
    ClkGfx_Fill(x, y, w, 1, color);
    ClkGfx_Fill(x, y + h - 1, w, 1, color);
    ClkGfx_Fill(x, y + 1, 1, h - 2, color);
    ClkGfx_Fill(x + w - 1, y + 1, 1, h - 2, color);
}

void ClkGfx_Text(int x, int y, int w, int h, const CLK_FONT *f, const char *s,
                 uint16_t fg, uint16_t bg, CLK_ALIGN align)
{
    draw_box(x, y, w, h, f, s, fg, bg, bg, align);
}

void ClkGfx_TextOnGradient(int x, int y, int w, int h, const CLK_FONT *f, const char *s,
                           uint16_t fg, uint16_t top, uint16_t bottom, CLK_ALIGN align)
{
    draw_box(x, y, w, h, f, s, fg, top, bottom, align);
}
