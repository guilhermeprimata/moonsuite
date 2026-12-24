/* MOONLOFI 240x240 RGB565 Cozy Graphics Engine + Zero-Trig Circular Hold Ring + QR Code */
#include "mlf/ui.h"
#include <string.h>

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

void mlf_gfx_init(mlf_gfx_t *g, uint16_t *fb)
{
    if (!g) return;
    g->fb = fb;
    g->dirty = false;
    g->dx0 = g->dy0 = MLF_UI_W;
    g->dx1 = g->dy1 = 0u;
}

void mlf_gfx_mark_dirty(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!g || w == 0u || h == 0u || x >= MLF_UI_W || y >= MLF_UI_H) return;
    uint16_t x1 = (uint16_t)(x + w);
    uint16_t y1 = (uint16_t)(y + h);
    if (x1 > MLF_UI_W) x1 = MLF_UI_W;
    if (y1 > MLF_UI_H) y1 = MLF_UI_H;
    if (x >= x1 || y >= y1) return;

    if (!g->dirty) {
        g->dirty = true;
        g->dx0 = x; g->dy0 = y;
        g->dx1 = x1; g->dy1 = y1;
    } else {
        if (x < g->dx0) g->dx0 = x;
        if (y < g->dy0) g->dy0 = y;
        if (x1 > g->dx1) g->dx1 = x1;
        if (y1 > g->dy1) g->dy1 = y1;
    }
}

void mlf_gfx_clear_dirty(mlf_gfx_t *g)
{
    if (!g) return;
    g->dirty = false;
    g->dx0 = g->dy0 = MLF_UI_W;
    g->dx1 = g->dy1 = 0u;
}

void mlf_gfx_put_pixel(mlf_gfx_t *g, int x, int y, uint16_t color)
{
    if (!g || !g->fb || x < 0 || y < 0 || x >= (int)MLF_UI_W || y >= (int)MLF_UI_H) return;
    g->fb[(uint32_t)y * MLF_UI_W + (uint32_t)x] = color;
    mlf_gfx_mark_dirty(g, (uint16_t)x, (uint16_t)y, 1u, 1u);
}

static inline void put_px_fast(mlf_gfx_t *g, int x, int y, uint16_t color)
{
    if (x >= 0 && x < (int)MLF_UI_W && y >= 0 && y < (int)MLF_UI_H) {
        g->fb[(uint32_t)y * MLF_UI_W + (uint32_t)x] = color;
    }
}

void mlf_gfx_fill_rect(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (!g || !g->fb || w == 0u || h == 0u || x >= MLF_UI_W || y >= MLF_UI_H) return;
    uint16_t x1 = (uint16_t)(x + w);
    uint16_t y1 = (uint16_t)(y + h);
    if (x1 > MLF_UI_W) x1 = MLF_UI_W;
    if (y1 > MLF_UI_H) y1 = MLF_UI_H;
    if (x >= x1 || y >= y1) return;

    for (uint16_t py = y; py < y1; ++py) {
        uint16_t *row = &g->fb[(uint32_t)py * MLF_UI_W];
        for (uint16_t px = x; px < x1; ++px) row[px] = color;
    }
    mlf_gfx_mark_dirty(g, x, y, (uint16_t)(x1 - x), (uint16_t)(y1 - y));
}

void mlf_gfx_draw_rect(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0u || h == 0u) return;
    mlf_gfx_fill_rect(g, x, y, w, 1u, color);
    if (h > 1u) mlf_gfx_fill_rect(g, x, (uint16_t)(y + h - 1u), w, 1u, color);
    if (h > 2u) {
        mlf_gfx_fill_rect(g, x, (uint16_t)(y + 1u), 1u, (uint16_t)(h - 2u), color);
        if (w > 1u) mlf_gfx_fill_rect(g, (uint16_t)(x + w - 1u), (uint16_t)(y + 1u), 1u, (uint16_t)(h - 2u), color);
    }
}

void mlf_gfx_draw_panel(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                        uint16_t fill, uint16_t border)
{
    if (w < 2u || h < 2u) return;
    mlf_gfx_fill_rect(g, x, y, w, h, fill);
    mlf_gfx_draw_rect(g, x, y, w, h, border);
}

void mlf_gfx_draw_line(mlf_gfx_t *g, int x0, int y0, int x1, int y1, uint16_t color)
{
    if (!g || !g->fb) return;
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    int minx = x0 < x1 ? x0 : x1;
    int maxx = x0 > x1 ? x0 : x1;
    int miny = y0 < y1 ? y0 : y1;
    int maxy = y0 > y1 ? y0 : y1;

    for (;;) {
        put_px_fast(g, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= (int)MLF_UI_W) maxx = (int)MLF_UI_W - 1;
    if (maxy >= (int)MLF_UI_H) maxy = (int)MLF_UI_H - 1;
    if (maxx >= minx && maxy >= miny) {
        mlf_gfx_mark_dirty(g, (uint16_t)minx, (uint16_t)miny,
                           (uint16_t)(maxx - minx + 1), (uint16_t)(maxy - miny + 1));
    }
}

void mlf_gfx_draw_circle(mlf_gfx_t *g, int cx, int cy, int r, uint16_t color)
{
    if (!g || !g->fb || r <= 0) return;
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        put_px_fast(g, cx + x, cy + y, color);
        put_px_fast(g, cx + y, cy + x, color);
        put_px_fast(g, cx - y, cy + x, color);
        put_px_fast(g, cx - x, cy + y, color);
        put_px_fast(g, cx - x, cy - y, color);
        put_px_fast(g, cx - y, cy - x, color);
        put_px_fast(g, cx + y, cy - x, color);
        put_px_fast(g, cx + x, cy - y, color);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x + 1); }
    }
    int x0 = cx - r; if (x0 < 0) x0 = 0;
    int y0 = cy - r; if (y0 < 0) y0 = 0;
    mlf_gfx_mark_dirty(g, (uint16_t)x0, (uint16_t)y0, (uint16_t)(r * 2 + 1), (uint16_t)(r * 2 + 1));
}

void mlf_gfx_fill_circle(mlf_gfx_t *g, int cx, int cy, int r, uint16_t color)
{
    if (!g || !g->fb || r <= 0) return;
    for (int dy = -r; dy <= r; ++dy) {
        int py = cy + dy;
        if (py < 0 || py >= (int)MLF_UI_H) continue;
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
        int x0 = cx - dx;
        int x1 = cx + dx;
        if (x0 < 0) x0 = 0;
        if (x1 >= (int)MLF_UI_W) x1 = (int)MLF_UI_W - 1;
        if (x1 >= x0) {
            uint16_t *row = &g->fb[(uint32_t)py * MLF_UI_W];
            for (int px = x0; px <= x1; ++px) row[px] = color;
        }
    }
    int bx = cx - r; if (bx < 0) bx = 0;
    int by = cy - r; if (by < 0) by = 0;
    mlf_gfx_mark_dirty(g, (uint16_t)bx, (uint16_t)by, (uint16_t)(r * 2 + 1), (uint16_t)(r * 2 + 1));
}

void mlf_gfx_draw_circle_ring(mlf_gfx_t *g, int cx, int cy, int r, int thickness,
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
            mlf_gfx_fill_rect(g, (uint16_t)(px > 0 ? px : 0), (uint16_t)(py > 0 ? py : 0), 2u, 2u, col);
        }
    }
}

void mlf_gfx_draw_qr(mlf_gfx_t *g, uint16_t x, uint16_t y, uint8_t scale, const char *text)
{
    if (!g || !text || scale == 0u) return;
    uint8_t mods[29 * 29];
    int size = mlf_qr_encode(text, mods);
    if (size <= 0) return;

    mlf_gfx_fill_rect(g, x, y, (uint16_t)((size + 4) * scale), (uint16_t)((size + 4) * scale), 0xF79Cu);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (mods[r * size + c]) {
                mlf_gfx_fill_rect(g, (uint16_t)(x + (c + 2) * scale),
                                  (uint16_t)(y + (r + 2) * scale), scale, scale, 0x1063u);
            }
        }
    }
}
