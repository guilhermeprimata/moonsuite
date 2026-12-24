/* MOONACID v2.0 — 240x240 RGB565 Cyberpunk Graphics Primitives + Zero-Trig Circular Hold Ring */
#include "mna/ui.h"
#include <string.h>

/* Precomputed 64-point unit circle Q7 (starting at 12 o'clock clockwise) for zero-trig Hold Ring */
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

void mna_gfx_init(mna_gfx_t *g, uint16_t *fb)
{
    if (!g) return;
    g->fb = fb;
    g->dirty = false;
    g->dx0 = MNA_UI_W; g->dy0 = MNA_UI_H;
    g->dx1 = 0u;       g->dy1 = 0u;
}

void mna_gfx_mark_dirty(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!g || w == 0u || h == 0u || x >= MNA_UI_W || y >= MNA_UI_H) return;
    uint16_t x1 = (uint16_t)(((uint32_t)x + w > MNA_UI_W) ? MNA_UI_W : (x + w));
    uint16_t y1 = (uint16_t)(((uint32_t)y + h > MNA_UI_H) ? MNA_UI_H : (y + h));
    if (x >= x1 || y >= y1) return;

    if (!g->dirty) {
        g->dirty = true;
        g->dx0 = x; g->dy0 = y;
        g->dx1 = x1; g->dy1 = y1;
    } else {
        if (x  < g->dx0) g->dx0 = x;
        if (y  < g->dy0) g->dy0 = y;
        if (x1 > g->dx1) g->dx1 = x1;
        if (y1 > g->dy1) g->dy1 = y1;
    }
}

void mna_gfx_clear_dirty(mna_gfx_t *g)
{
    if (!g) return;
    g->dirty = false;
    g->dx0 = MNA_UI_W; g->dy0 = MNA_UI_H;
    g->dx1 = 0u;       g->dy1 = 0u;
}

void mna_gfx_put_pixel(mna_gfx_t *g, int x, int y, uint16_t color)
{
    if (!g || !g->fb || x < 0 || y < 0 || x >= (int)MNA_UI_W || y >= (int)MNA_UI_H) return;
    g->fb[(uint32_t)y * MNA_UI_W + (uint32_t)x] = color;
    mna_gfx_mark_dirty(g, (uint16_t)x, (uint16_t)y, 1u, 1u);
}

void mna_gfx_fill_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (!g || !g->fb || w == 0u || h == 0u || x >= MNA_UI_W || y >= MNA_UI_H) return;
    uint16_t x1 = (uint16_t)(((uint32_t)x + w > MNA_UI_W) ? MNA_UI_W : (x + w));
    uint16_t y1 = (uint16_t)(((uint32_t)y + h > MNA_UI_H) ? MNA_UI_H : (y + h));
    if (x >= x1 || y >= y1) return;

    for (uint16_t py = y; py < y1; ++py) {
        uint16_t *row = &g->fb[(uint32_t)py * MNA_UI_W];
        for (uint16_t px = x; px < x1; ++px) {
            row[px] = color;
        }
    }
    mna_gfx_mark_dirty(g, x, y, (uint16_t)(x1 - x), (uint16_t)(y1 - y));
}

void mna_gfx_draw_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0u || h == 0u) return;
    mna_gfx_fill_rect(g, x, y, w, 1u, color);
    if (h > 1u) mna_gfx_fill_rect(g, x, (uint16_t)(y + h - 1u), w, 1u, color);
    if (h > 2u) {
        mna_gfx_fill_rect(g, x, (uint16_t)(y + 1u), 1u, (uint16_t)(h - 2u), color);
        if (w > 1u) mna_gfx_fill_rect(g, (uint16_t)(x + w - 1u), (uint16_t)(y + 1u), 1u, (uint16_t)(h - 2u), color);
    }
}

void mna_gfx_draw_line(mna_gfx_t *g, int x0, int y0, int x1, int y1, uint16_t color)
{
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        mna_gfx_put_pixel(g, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void mna_gfx_draw_circle_ring(mna_gfx_t *g, int cx, int cy, int r, int thickness,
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
            mna_gfx_fill_rect(g, (uint16_t)(px > 0 ? px : 0), (uint16_t)(py > 0 ? py : 0), 2u, 2u, col);
        }
    }
}

void mna_gfx_draw_qr(mna_gfx_t *g, uint16_t x, uint16_t y, uint8_t scale, const char *text)
{
    if (!g || !text || scale == 0u) return;
    uint8_t mods[29 * 29];
    int size = mna_qr_encode(text, mods);
    if (size <= 0) return;

    mna_gfx_fill_rect(g, x, y, (uint16_t)((size + 4) * scale), (uint16_t)((size + 4) * scale), 0xFFFFu);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (mods[r * size + c]) {
                mna_gfx_fill_rect(g, (uint16_t)(x + (c + 2) * scale),
                                  (uint16_t)(y + (r + 2) * scale), scale, scale, 0x0000u);
            }
        }
    }
}
