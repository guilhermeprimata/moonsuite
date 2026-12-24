#include "ms/ms_app.h"
#include "ms_hal.h"
#include "mna/ui.h"

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8u) << 8) | (((g) & 0xFCu) << 3) | ((b) >> 3)))

#define COL_BG      RGB565(10, 12, 22)
#define COL_HEADER  RGB565(20, 24, 42)
#define COL_CARD    RGB565(18, 22, 36)
#define COL_CARD_HI RGB565(28, 36, 58)
#define COL_DIM     RGB565(120, 132, 160)
#define COL_WHITE   0xFFFFu

typedef struct {
    const char *title;
    const char *mascot;
    const char *sub;
    uint16_t    accent;
} ms_card_info_t;

static const ms_card_info_t k_cards[MS_SLOT_COUNT] = {
    { "1 MOONACID", "ACID BLOB", "303 + RAVE",   RGB565(40, 255, 110) },
    { "2 MOONLOFI", "LO-FI CAT", "TAPE CHILL",   RGB565(255, 178, 56) },
    { "3 MOONDRUM", "BEAT-BOT",  "11-TK DRUM",   RGB565(40, 230, 255) },
    { "4 MOONHOP",  "BOOMBOX",   "GOLDEN ERA",   RGB565(255, 80, 210) }
};

static void draw_mascot_icon(mna_gfx_t *g, uint8_t idx, uint16_t cx, uint16_t cy,
                             uint16_t accent, uint16_t bg, uint16_t frame, bool sel)
{
    int dy = sel ? ((frame & 2u) ? -2 : 0) : 0;
    int y = (int)cy + dy;
    int x = (int)cx;

    switch (idx) {
    case 0: { /* Acid Blob: squishy dome + eyes */
        mna_gfx_fill_rect(g, (uint16_t)(x - 12), (uint16_t)(y - 6), 24u, 14u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 9),  (uint16_t)(y - 10), 18u, 4u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 14), (uint16_t)(y + 4), 28u, 4u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 7),  (uint16_t)(y - 4), 4u, 4u, bg);
        mna_gfx_fill_rect(g, (uint16_t)(x + 3),  (uint16_t)(y - 4), 4u, 4u, bg);
        if ((frame & 7u) != 0u) {
            mna_gfx_fill_rect(g, (uint16_t)(x - 4), (uint16_t)(y + 2), 8u, 2u, bg);
        }
        break;
    }
    case 1: { /* Lo-Fi Cat: ears + head + headphones */
        mna_gfx_fill_rect(g, (uint16_t)(x - 10), (uint16_t)(y - 11), 5u, 5u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x + 5),  (uint16_t)(y - 11), 5u, 5u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 10), (uint16_t)(y - 6), 20u, 14u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 13), (uint16_t)(y - 4), 3u, 8u, COL_WHITE);
        mna_gfx_fill_rect(g, (uint16_t)(x + 10), (uint16_t)(y - 4), 3u, 8u, COL_WHITE);
        mna_gfx_fill_rect(g, (uint16_t)(x - 6),  (uint16_t)(y - 2), 3u, 3u, bg);
        mna_gfx_fill_rect(g, (uint16_t)(x + 3),  (uint16_t)(y - 2), 3u, 3u, bg);
        mna_gfx_fill_rect(g, (uint16_t)(x - 2),  (uint16_t)(y + 3), 4u, 2u, bg);
        break;
    }
    case 2: { /* Beat-Bot: antenna + visor + LED mouth */
        mna_gfx_fill_rect(g, (uint16_t)(x - 1),  (uint16_t)(y - 13), 2u, 5u, COL_WHITE);
        mna_gfx_fill_rect(g, (uint16_t)(x - 11), (uint16_t)(y - 8), 22u, 16u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 8),  (uint16_t)(y - 4), 16u, 5u, bg);
        uint16_t eye_c = (frame & 1u) ? COL_WHITE : accent;
        mna_gfx_fill_rect(g, (uint16_t)(x - 6),  (uint16_t)(y - 3), 4u, 3u, eye_c);
        mna_gfx_fill_rect(g, (uint16_t)(x + 2),  (uint16_t)(y - 3), 4u, 3u, eye_c);
        mna_gfx_fill_rect(g, (uint16_t)(x - 6),  (uint16_t)(y + 4), 12u, 2u, bg);
        break;
    }
    default: { /* Boombox Buddy: handle + twin speakers */
        mna_gfx_fill_rect(g, (uint16_t)(x - 7),  (uint16_t)(y - 11), 14u, 3u, COL_WHITE);
        mna_gfx_fill_rect(g, (uint16_t)(x - 13), (uint16_t)(y - 8), 26u, 16u, accent);
        mna_gfx_fill_rect(g, (uint16_t)(x - 10), (uint16_t)(y - 4), 7u, 8u, bg);
        mna_gfx_fill_rect(g, (uint16_t)(x + 3),  (uint16_t)(y - 4), 7u, 8u, bg);
        if (sel && (frame & 1u)) {
            mna_gfx_fill_rect(g, (uint16_t)(x - 8), (uint16_t)(y - 2), 3u, 4u, COL_WHITE);
            mna_gfx_fill_rect(g, (uint16_t)(x + 5), (uint16_t)(y - 2), 3u, 4u, COL_WHITE);
        }
        mna_gfx_fill_rect(g, (uint16_t)(x - 2),  (uint16_t)(y - 2), 4u, 4u, bg);
        break;
    }
    }
}

void ms_launcher_init(ms_launcher_t *l, uint16_t *fb, uint8_t initial_sel)
{
    l->active = true;
    l->selected = (initial_sel < MS_SLOT_COUNT) ? initial_sel : 0u;
    l->anim_ms = 0u;
    l->anim_frame = 0u;
    l->needs_redraw = true;
    l->dirty = true;
    l->fb = fb;
}

void ms_launcher_service(ms_launcher_t *l, uint32_t dt_ms)
{
    if (!l || !l->active) return;
    l->anim_ms += dt_ms;
    if (l->anim_ms >= 220u) {
        l->anim_ms = 0u;
        l->anim_frame++;
        l->needs_redraw = true;
    }
}

void ms_launcher_render(ms_launcher_t *l, const ms_meta_t *meta)
{
    (void)meta;
    if (!l || !l->active || !l->fb || !l->needs_redraw) return;

    mna_gfx_t g;
    mna_gfx_init(&g, l->fb);
    mna_gfx_fill_rect(&g, 0u, 0u, MS_DISP_W, MS_DISP_H, COL_BG);

    /* Top header */
    mna_gfx_fill_rect(&g, 0u, 0u, MS_DISP_W, 22u, COL_HEADER);
    mna_gfx_draw_text(&g, 8u, 7u, "MOONSUITE FM-1", COL_WHITE, COL_HEADER, 1u);
    mna_gfx_draw_text(&g, 168u, 7u, "4-IN-1", RGB565(40, 255, 110), COL_HEADER, 1u);

    /* 2x2 Cards */
    for (uint8_t i = 0u; i < MS_SLOT_COUNT; ++i) {
        uint16_t col = (uint16_t)(i & 1u);
        uint16_t row = (uint16_t)(i >> 1u);
        uint16_t x = (uint16_t)(6u + col * 116u);
        uint16_t y = (uint16_t)(28u + row * 94u);
        uint16_t w = 112u;
        uint16_t h = 88u;
        bool sel = (i == l->selected);
        uint16_t bg = sel ? COL_CARD_HI : COL_CARD;
        uint16_t bd = sel ? k_cards[i].accent : RGB565(48, 56, 80);

        mna_gfx_fill_rect(&g, x, y, w, h, bg);
        mna_gfx_draw_rect(&g, x, y, w, h, bd);
        if (sel) {
            mna_gfx_draw_rect(&g, (uint16_t)(x + 1u), (uint16_t)(y + 1u),
                              (uint16_t)(w - 2u), (uint16_t)(h - 2u), bd);
        }

        /* Title */
        mna_gfx_draw_text(&g, (uint16_t)(x + 6u), (uint16_t)(y + 6u),
                          k_cards[i].title, sel ? COL_WHITE : k_cards[i].accent, bg, 1u);

        /* Mascot pixel-art */
        draw_mascot_icon(&g, i, (uint16_t)(x + w / 2u), (uint16_t)(y + 42u),
                         k_cards[i].accent, bg, l->anim_frame, sel);

        /* Subtitle */
        mna_gfx_draw_text(&g, (uint16_t)(x + 8u), (uint16_t)(y + 72u),
                          k_cards[i].sub, sel ? k_cards[i].accent : COL_DIM, bg, 1u);
    }

    /* Footer */
    mna_gfx_fill_rect(&g, 0u, 218u, MS_DISP_W, 22u, COL_HEADER);
    mna_gfx_draw_text(&g, 8u, 225u, "PLAY/K1-4:OPEN  HOME+GLO:EXIT", COL_DIM, COL_HEADER, 1u);

    l->needs_redraw = false;
    l->dirty = true;
}
