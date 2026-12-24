#ifndef MLF_UI_HEADER_H
#define MLF_UI_HEADER_H

#include "mlf/engine.h"
#include <stdbool.h>
#include <stdint.h>

#define MLF_UI_W 240u
#define MLF_UI_H 240u

/* GFX framebuffer + dirty rectangle tracker */
typedef struct {
    uint16_t *fb;
    bool      dirty;
    uint16_t  dx0, dy0, dx1, dy1;
} mlf_gfx_t;

void mlf_gfx_init(mlf_gfx_t *g, uint16_t *fb);
void mlf_gfx_clear_dirty(mlf_gfx_t *g);
void mlf_gfx_mark_dirty(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void mlf_gfx_put_pixel(mlf_gfx_t *g, int x, int y, uint16_t c);
void mlf_gfx_fill_rect(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c);
void mlf_gfx_draw_rect(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c);
void mlf_gfx_draw_line(mlf_gfx_t *g, int x0, int y0, int x1, int y1, uint16_t c);
void mlf_gfx_draw_circle(mlf_gfx_t *g, int cx, int cy, int r, uint16_t c);
void mlf_gfx_fill_circle(mlf_gfx_t *g, int cx, int cy, int r, uint16_t c);
void mlf_gfx_draw_circle_ring(mlf_gfx_t *g, int cx, int cy, int r, int thickness,
                              uint16_t pct_0_100, uint16_t fg, uint16_t bg);
void mlf_gfx_draw_panel(mlf_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                        uint16_t fill, uint16_t border);
void mlf_gfx_draw_char(mlf_gfx_t *g, uint16_t x, uint16_t y, char ch,
                       uint16_t fg, uint16_t bg, uint8_t scale);
void mlf_gfx_draw_text(mlf_gfx_t *g, uint16_t x, uint16_t y, const char *s,
                       uint16_t fg, uint16_t bg, uint8_t scale);
int  mlf_qr_encode(const char *text, uint8_t out_modules[29 * 29]);
void mlf_gfx_draw_qr(mlf_gfx_t *g, uint16_t x, uint16_t y, uint8_t scale, const char *text);

/* UI Pages */
typedef enum {
    MLF_PAGE_SPLASH = 0,
    MLF_PAGE_MIXER,       /* 7 HOME tap: Live 4-track Mixer + Rainy Window Cat Cockpit */
    MLF_PAGE_MAIN,        /* 7 HOME hold: K1:BPM, K2:SWING, K3:STEPS (4..64), K4:CAOS */
    MLF_PAGE_TRACK,       /* OCT- tap: Track step grid + preset & 4 timbre macros + Cat */
    MLF_PAGE_FX,          /* 1 FX tap: 5 sub-pages (1/5 FLT, 2/5 SAT, 3/5 DLY, 4/5 REV, 5/5 FX MIX) */
    MLF_PAGE_CHOP,        /* 12 REC tap: CHOP_FX 4-track Chop Mix Mixer (K1..K4 = 0..100%) */
    MLF_PAGE_ABOUT,       /* About + QR + Diagnostics */
    MLF_PAGE_SCREENSAVER, /* 20s idle cassette + cat + live amber oscilloscope */
    MLF_PAGE_COUNT
} mlf_ui_page_t;

/* Hold-confirmation actions with circular progress ring */
typedef enum {
    MLF_HOLD_NONE = 0,
    MLF_HOLD_CHOP_ALL_100,    /* 12 REC hold -> set ALL 4 tracks CHOP MIX = 100% */
    MLF_HOLD_NEW_FULL_BEAT,   /* 6 GLO hold -> compose brand new 4-track Lo-Fi beat */
    MLF_HOLD_NEW_PRESET_T1,   /* 8 SAVE hold -> new preset + CAOS params Track 1 */
    MLF_HOLD_NEW_PRESET_T2,   /* 9 ARP hold -> new preset + CAOS params Track 2 */
    MLF_HOLD_NEW_PRESET_T3,   /* 10 SEQ hold -> new preset + CAOS params Track 3 */
    MLF_HOLD_NEW_PRESET_T4,   /* 11 PLAY hold -> new preset + CAOS params Track 4 */
    MLF_HOLD_OPEN_MAIN,       /* 7 HOME hold -> open MAIN page */
    MLF_HOLD_SAVE_FLASH       /* OCT- hold -> manual Flash save */
} mlf_hold_action_t;

typedef struct {
    mlf_gfx_t         gfx;
    mlf_ui_page_t     page;
    mlf_ui_page_t     prev_page;
    uint8_t           selected_track; /* 0..3 */
    uint8_t           step_page;      /* 0..3 (1-16, 17-32, 33-48, 49-64) */
    uint8_t           fx_subpage;     /* 0..4 (1/5..5/5) */
    uint8_t           selected_step;  /* 0..63 */

    /* Live 27-Key CHOP remix tracking */
    uint32_t          chop_key_mask;
    uint8_t           chop_white;     /* 0..15 or 255 */
    uint8_t           chop_black;     /* 0..10 or 255 */

    /* Button hold tracking & circular progress ring */
    bool              btn_down[MLF_BTN_COUNT];
    uint16_t          btn_hold_ms[MLF_BTN_COUNT];
    bool              btn_hold_fired[MLF_BTN_COUNT];
    mlf_hold_action_t active_hold;
    uint8_t           hold_pct;       /* 0..100 */
    bool              hold_overlay_visible;

    /* Toast status message */
    char              toast[32];
    uint16_t          toast_ms;

    /* Idle screensaver & animation counters */
    uint32_t          idle_ms;
    uint32_t          anim_ms;
    uint16_t          anim_frame;
    bool              needs_full_redraw;
    bool              anim_dirty;
    uint8_t           last_play_step;
    bool              last_playing;
    bool              last_auto_mode;
    uint8_t           last_vu_px[MLF_NUM_TRACKS];
    bool              manual_save_req;
} mlf_ui_t;

void    mlf_ui_init(mlf_ui_t *ui, uint16_t *fb);
void    mlf_ui_toast(mlf_ui_t *ui, const char *msg);
void    mlf_ui_set_page(mlf_ui_t *ui, mlf_ui_page_t page);
void    mlf_ui_service(mlf_ui_t *ui, mlf_engine_t *eng, uint32_t dt_ms);
void    mlf_ui_on_button(mlf_ui_t *ui, mlf_engine_t *eng, uint16_t btn_id, bool pressed);
void    mlf_ui_on_key(mlf_ui_t *ui, mlf_engine_t *eng, uint16_t key_id, bool pressed);
void    mlf_ui_on_encoder(mlf_ui_t *ui, mlf_engine_t *eng, uint16_t enc_id, int16_t delta);
void    mlf_ui_render(mlf_ui_t *ui, const mlf_engine_t *eng);
uint8_t mlf_ui_btn_led(const mlf_ui_t *ui, const mlf_engine_t *eng, uint16_t btn_id);
uint8_t mlf_ui_key_led(const mlf_ui_t *ui, const mlf_engine_t *eng, uint16_t key_id);

#endif /* MLF_UI_HEADER_H */
