#ifndef MNA_UI_HEADER_H
#define MNA_UI_HEADER_H

#include "mna/engine.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_UI_W 240u
#define MNA_UI_H 240u
#define MNA_SCREENSAVER_TIMEOUT_MS 20000u

/* GFX framebuffer + dirty rectangle tracker */
typedef struct {
    uint16_t *fb;
    bool      dirty;
    uint16_t  dx0, dy0, dx1, dy1;
} mna_gfx_t;

void mna_gfx_init(mna_gfx_t *g, uint16_t *fb);
void mna_gfx_clear_dirty(mna_gfx_t *g);
void mna_gfx_mark_dirty(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void mna_gfx_put_pixel(mna_gfx_t *g, int x, int y, uint16_t c);
void mna_gfx_fill_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c);
void mna_gfx_draw_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c);
void mna_gfx_draw_line(mna_gfx_t *g, int x0, int y0, int x1, int y1, uint16_t c);
void mna_gfx_draw_circle_ring(mna_gfx_t *g, int cx, int cy, int r, int thickness,
                              uint16_t pct_0_100, uint16_t fg, uint16_t bg);
void mna_gfx_draw_char(mna_gfx_t *g, uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg, uint8_t scale);
void mna_gfx_draw_text(mna_gfx_t *g, uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);
void mna_gfx_draw_qr(mna_gfx_t *g, uint16_t x, uint16_t y, uint8_t scale, const char *text);
int  mna_qr_encode(const char *text, uint8_t out_modules[29 * 29]);

/* Unified v2.0 UI Pages */
typedef enum {
    MNA_PAGE_SPLASH = 0,
    MNA_PAGE_MIXER,       /* 7 HOME tap: Live Performance 4-Track Mixer + Acid Blob */
    MNA_PAGE_MAIN,        /* 7 HOME hold: BPM / SWING / STEPS (4..64) / CAOS */
    MNA_PAGE_TRACK,       /* Active track step grid + preset + 4 macros + Acid Blob */
    MNA_PAGE_FX,          /* 1 FX tap: 5-Page Global FX (1/5 FLT..4/5 REV, 5/5 FX MIX) */
    MNA_PAGE_CHOP,        /* 12 REC tap: CHOP_FX 4-Track Chop Mix Mixer + live 27-Key HUD */
    MNA_PAGE_ABOUT,       /* Projeto Primata AudioTech + QR + FM-1 Diagnostics */
    MNA_PAGE_SCREENSAVER, /* 20s idle deep-space oscilloscope + Acid Blob + VFD bars */
    MNA_PAGE_COUNT
} mna_ui_page_t;

/* Hold-confirmation actions with circular confirmation ring */
typedef enum {
    MNA_HOLD_NONE = 0,
    MNA_HOLD_CHOP_ALL_100,    /* 12 REC hold -> set ALL 4 tracks CHOP MIX = 100% */
    MNA_HOLD_NEW_FULL_TRACK,  /* 6 GLO hold -> generate brand new 4-track Acid track */
    MNA_HOLD_NEW_PRESET_T1,   /* 8 SAVE hold -> new preset + CAOS params Track 1 */
    MNA_HOLD_NEW_PRESET_T2,   /* 9 ARP hold -> new preset + CAOS params Track 2 */
    MNA_HOLD_NEW_PRESET_T3,   /* 10 SEQ hold -> new preset + CAOS params Track 3 */
    MNA_HOLD_NEW_PRESET_T4,   /* 11 PLAY hold -> new preset + CAOS params Track 4 */
    MNA_HOLD_OPEN_MAIN,       /* 7 HOME hold -> open MAIN page */
    MNA_HOLD_SAVE_FLASH       /* OCT- hold -> manual Flash save */
} mna_hold_action_t;

typedef struct {
    mna_gfx_t         gfx;
    mna_ui_page_t     page;
    mna_ui_page_t     prev_page;
    uint8_t           selected_track; /* 0..3 */
    uint8_t           step_page;      /* 0..3 (1-16, 17-32, 33-48, 49-64) */
    uint8_t           fx_subpage;     /* 0..4 (1/5..5/5) */
    uint8_t           selected_step;  /* 0..63 */

    /* Live 27-Key CHOP remix tracking */
    uint32_t          chop_key_mask;
    uint8_t           chop_white;     /* 0..15 or 255 */
    uint8_t           chop_black;     /* 0..10 or 255 */

    /* Button hold tracking & circular progress ring */
    bool              btn_down[MNA_BTN_COUNT];
    uint16_t          btn_hold_ms[MNA_BTN_COUNT];
    bool              btn_hold_fired[MNA_BTN_COUNT];
    mna_hold_action_t active_hold;
    uint8_t           hold_pct;       /* 0..100 */
    bool              hold_overlay_visible;

    /* Non-blocking toast banner */
    char              toast[28];
    uint16_t          toast_ms;

    /* Idle screensaver & dirty-rect animation state */
    uint32_t          idle_ms;
    uint32_t          anim_ms;
    uint16_t          anim_frame;
    bool              needs_full_redraw;
    bool              anim_dirty;
    uint8_t           last_play_step;
    bool              last_playing;
    bool              last_auto_mode;
    uint8_t           last_vu_px[MNA_NUM_TRACKS];
    bool              manual_save_req;
} mna_ui_t;

void    mna_ui_init(mna_ui_t *ui, uint16_t *fb);
void    mna_ui_set_page(mna_ui_t *ui, mna_ui_page_t page);
void    mna_ui_service(mna_ui_t *ui, mna_engine_t *eng, uint32_t dt_ms);
void    mna_ui_on_button(mna_ui_t *ui, mna_engine_t *eng, uint16_t btn_id, bool pressed);
void    mna_ui_on_key(mna_ui_t *ui, mna_engine_t *eng, uint16_t key_id, bool pressed);
void    mna_ui_on_encoder(mna_ui_t *ui, mna_engine_t *eng, uint16_t enc_id, int16_t delta);
void    mna_ui_render(mna_ui_t *ui, const mna_engine_t *eng);
uint8_t mna_ui_btn_led(const mna_ui_t *ui, const mna_engine_t *eng, uint16_t btn_id);
uint8_t mna_ui_key_led(const mna_ui_t *ui, const mna_engine_t *eng, uint16_t key_id);

#ifdef __cplusplus
}
#endif

#endif /* MNA_UI_HEADER_H */
