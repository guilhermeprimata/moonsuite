/* MoonDrum 240x240 RGB565 Dirty-Rect Graphics + Compact 5x7 Font */
#include "md/ui.h"
#include <string.h>

void md_gfx_init(md_gfx_t *g, uint16_t *fb)
{
    if (!g) return;
    g->fb = fb;
    g->dirty = false;
    g->dx0 = MD_UI_W; g->dy0 = MD_UI_H;
    g->dx1 = 0u; g->dy1 = 0u;
}

void md_gfx_clear_dirty(md_gfx_t *g)
{
    if (!g) return;
    g->dirty = false;
    g->dx0 = MD_UI_W; g->dy0 = MD_UI_H;
    g->dx1 = 0u; g->dy1 = 0u;
}

void md_gfx_mark_dirty(md_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!g || w == 0u || h == 0u) return;
    uint16_t x1 = (uint16_t)((x + w > MD_UI_W) ? MD_UI_W : (x + w));
    uint16_t y1 = (uint16_t)((y + h > MD_UI_H) ? MD_UI_H : (y + h));
    if (!g->dirty) {
        g->dx0 = x; g->dy0 = y; g->dx1 = x1; g->dy1 = y1;
        g->dirty = true;
    } else {
        if (x < g->dx0) g->dx0 = x;
        if (y < g->dy0) g->dy0 = y;
        if (x1 > g->dx1) g->dx1 = x1;
        if (y1 > g->dy1) g->dy1 = y1;
    }
}

void md_gfx_fill_rect(md_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (!g || !g->fb || x >= MD_UI_W || y >= MD_UI_H) return;
    if (x + w > MD_UI_W) w = (uint16_t)(MD_UI_W - x);
    if (y + h > MD_UI_H) h = (uint16_t)(MD_UI_H - y);
    for (uint16_t r = 0u; r < h; ++r) {
        uint16_t *row = &g->fb[(uint32_t)(y + r) * MD_UI_W + x];
        for (uint16_t c = 0u; c < w; ++c) row[c] = color;
    }
    md_gfx_mark_dirty(g, x, y, w, h);
}

/* Precomputed 64-point unit circle Q7 (starting at 12 o'clock, clockwise) for zero-trig Hold Ring */
static const int8_t k_ring_x[64] = {
      0,  12,  25,  37,  49,  60,  71,  81,  90,  98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106,  98,  90,  81,  71,  60,  49,  37,  25,  12,
      0, -12, -25, -37, -49, -60, -71, -81, -90, -98,-106,-112,-117,-122,-125,-127,
   -127,-127,-125,-122,-117,-112,-106, -98, -90, -81, -71, -60, -49, -37, -25, -12
};
static const int8_t k_ring_y[64] = {
   -127,-127,-125,-122,-117,-112,-106, -98, -90, -81, -71, -60, -49, -37, -25, -12,
      0,  12,  25,  37,  49,  60,  71,  81,  90,  98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106,  98,  90,  81,  71,  60,  49,  37,  25,  12,
      0, -12, -25, -37, -49, -60, -71, -81, -90, -98,-106,-112,-117,-122,-125,-127
};

void md_gfx_draw_circle_ring(md_gfx_t *g, int cx, int cy, int r, int thickness,
                             uint16_t pct_0_100, uint16_t fg, uint16_t bg)
{
    if (!g || r <= 2) return;
    if (pct_0_100 > 100u) pct_0_100 = 100u;
    uint32_t lit_segs = ((uint32_t)pct_0_100 * 64u) / 100u;
    for (int t = 0; t < thickness; ++t) {
        int rad = r - t;
        if (rad < 2) break;
        for (uint32_t s = 0u; s < 64u; ++s) {
            int px = cx + ((int)k_ring_x[s] * rad) / 127;
            int py = cy + ((int)k_ring_y[s] * rad) / 127;
            uint16_t col = (s < lit_segs) ? fg : bg;
            if (px >= 0 && py >= 0 && px < (int)MD_UI_W && py < (int)MD_UI_H) {
                md_gfx_fill_rect(g, (uint16_t)px, (uint16_t)py, 2u, 2u, col);
            }
        }
    }
}

void md_gfx_draw_rect(md_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0u || h == 0u) return;
    md_gfx_fill_rect(g, x, y, w, 1u, color);
    md_gfx_fill_rect(g, x, (uint16_t)(y + h - 1u), w, 1u, color);
    md_gfx_fill_rect(g, x, y, 1u, h, color);
    md_gfx_fill_rect(g, (uint16_t)(x + w - 1u), y, 1u, h, color);
}

static const uint8_t k_font5x7[64][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* ' ' 32 */
    {0x00,0x00,0x5F,0x00,0x00}, /* ! */
    {0x00,0x07,0x00,0x07,0x00}, /* " */
    {0x14,0x7F,0x14,0x7F,0x14}, /* # */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* $ */
    {0x23,0x13,0x08,0x64,0x62}, /* % */
    {0x36,0x49,0x55,0x22,0x50}, /* & */
    {0x00,0x05,0x03,0x00,0x00}, /* ' */
    {0x00,0x1C,0x22,0x41,0x00}, /* ( */
    {0x00,0x41,0x22,0x1C,0x00}, /* ) */
    {0x14,0x08,0x3E,0x08,0x14}, /* * */
    {0x08,0x08,0x3E,0x08,0x08}, /* + */
    {0x00,0x50,0x30,0x00,0x00}, /* , */
    {0x08,0x08,0x08,0x08,0x08}, /* - */
    {0x00,0x60,0x60,0x00,0x00}, /* . */
    {0x20,0x10,0x08,0x04,0x02}, /* / */
    {0x3E,0x51,0x49,0x45,0x3E}, /* 0 */
    {0x00,0x42,0x7F,0x40,0x00}, /* 1 */
    {0x42,0x61,0x51,0x49,0x46}, /* 2 */
    {0x21,0x41,0x45,0x4B,0x31}, /* 3 */
    {0x18,0x14,0x12,0x7F,0x10}, /* 4 */
    {0x27,0x45,0x45,0x45,0x39}, /* 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, /* 6 */
    {0x01,0x71,0x09,0x05,0x03}, /* 7 */
    {0x36,0x49,0x49,0x49,0x36}, /* 8 */
    {0x06,0x49,0x49,0x29,0x1E}, /* 9 */
    {0x00,0x36,0x36,0x00,0x00}, /* : */
    {0x00,0x56,0x36,0x00,0x00}, /* ; */
    {0x08,0x14,0x22,0x41,0x00}, /* < */
    {0x14,0x14,0x14,0x14,0x14}, /* = */
    {0x00,0x41,0x22,0x14,0x08}, /* > */
    {0x02,0x01,0x51,0x09,0x06}, /* ? */
    {0x32,0x49,0x79,0x41,0x3E}, /* @ */
    {0x7E,0x11,0x11,0x11,0x7E}, /* A */
    {0x7F,0x49,0x49,0x49,0x36}, /* B */
    {0x3E,0x41,0x41,0x41,0x22}, /* C */
    {0x7F,0x41,0x41,0x22,0x1C}, /* D */
    {0x7F,0x49,0x49,0x49,0x41}, /* E */
    {0x7F,0x09,0x09,0x09,0x01}, /* F */
    {0x3E,0x41,0x49,0x49,0x7A}, /* G */
    {0x7F,0x08,0x08,0x08,0x7F}, /* H */
    {0x00,0x41,0x7F,0x41,0x00}, /* I */
    {0x20,0x40,0x41,0x3F,0x01}, /* J */
    {0x7F,0x08,0x14,0x22,0x41}, /* K */
    {0x7F,0x40,0x40,0x40,0x40}, /* L */
    {0x7F,0x02,0x0C,0x02,0x7F}, /* M */
    {0x7F,0x04,0x08,0x10,0x7F}, /* N */
    {0x3E,0x41,0x41,0x41,0x3E}, /* O */
    {0x7F,0x09,0x09,0x09,0x06}, /* P */
    {0x3E,0x41,0x51,0x21,0x5E}, /* Q */
    {0x7F,0x09,0x19,0x29,0x46}, /* R */
    {0x46,0x49,0x49,0x49,0x31}, /* S */
    {0x01,0x01,0x7F,0x01,0x01}, /* T */
    {0x3F,0x40,0x40,0x40,0x3F}, /* U */
    {0x1F,0x20,0x40,0x20,0x1F}, /* V */
    {0x3F,0x40,0x38,0x40,0x3F}, /* W */
    {0x63,0x14,0x08,0x14,0x63}, /* X */
    {0x07,0x08,0x70,0x08,0x07}, /* Y */
    {0x61,0x51,0x49,0x45,0x43}, /* Z */
    {0x00,0x7F,0x41,0x41,0x00}, /* [ */
    {0x02,0x04,0x08,0x10,0x20}, /* \ */
    {0x00,0x41,0x41,0x7F,0x00}, /* ] */
    {0x04,0x02,0x01,0x02,0x04}, /* ^ */
    {0x40,0x40,0x40,0x40,0x40}  /* _ */
};

void md_gfx_draw_text(md_gfx_t *g, uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (!g || !g->fb || !s || scale == 0u) return;
    uint16_t cx = x;
    while (*s) {
        char c = *s++;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        uint8_t idx = (c >= 32 && c < 96) ? (uint8_t)(c - 32) : 0u;
        const uint8_t *col = k_font5x7[idx];
        for (uint8_t i = 0u; i < 6u; ++i) {
            uint8_t bits = (i < 5u) ? col[i] : 0u;
            for (uint8_t r = 0u; r < 7u; ++r) {
                uint16_t px = (bits & (1u << r)) ? fg : bg;
                md_gfx_fill_rect(g, (uint16_t)(cx + i * scale), (uint16_t)(y + r * scale), scale, scale, px);
            }
        }
        cx = (uint16_t)(cx + 6u * scale);
        if (cx >= MD_UI_W) break;
    }
}
