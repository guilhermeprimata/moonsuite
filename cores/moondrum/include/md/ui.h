#ifndef MD_INCLUDE_UI_H
#define MD_INCLUDE_UI_H

#include "md/engine.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MD_UI_W 240u
#define MD_UI_H 240u
#define MD_UI_HOLD_MS 700u
#define MD_SCREENSAVER_TIMEOUT_MS 20000u

typedef enum {
    MD_PAGE_SPLASH = 0,
    MD_PAGE_STEPS,
    MD_PAGE_VOICE,
    MD_PAGE_MIXER,
    MD_PAGE_CHOP,
    MD_PAGE_STYLE,
    MD_PAGE_MAIN,
    MD_PAGE_FX,
    MD_PAGE_PERF,
    MD_PAGE_LIVE,
    MD_PAGE_SONG,
    MD_PAGE_LENGTH,
    MD_PAGE_GLOBAL,
    MD_PAGE_ABOUT,
    MD_PAGE_SCREENSAVER,
    MD_PAGE_COUNT
} md_ui_page_t;

typedef enum {
    MD_HOLD_NONE = 0,
    MD_HOLD_CHOP_ALL_100,
    MD_HOLD_NEW_FULL_BEAT,
    MD_HOLD_OPEN_MIXER,
    MD_HOLD_PRESET_KICK,
    MD_HOLD_PRESET_CLAP,
    MD_HOLD_PRESET_RIDE,
    MD_HOLD_PRESET_HATS
} md_hold_action_t;

typedef struct {
    uint16_t *fb;
    bool      dirty;
    uint16_t  dx0, dy0, dx1, dy1;
} md_gfx_t;

typedef struct {
    md_gfx_t     gfx;
    md_ui_page_t page;
    md_ui_page_t prev_page;
    uint8_t      selected_track;   /* 0..10 */
    uint8_t      selected_step;    /* 0..63 */
    uint8_t      step_page;        /* 0..3 (1..16 .. 49..64) */
    uint8_t      edit_part;        /* 0=A, 1=B (allows editing B while A plays!) */
    uint8_t      live_row;         /* 0:VOL 1:REV 2:LPF 3:SAT 4:DLY */
    uint8_t      live_slot;        /* 0..3 */
    uint8_t      live_mute;        /* 4-bit chain mute */
    uint8_t      live_solo;        /* 4-bit chain solo */
    bool         mixer_sends_mode; /* false: VOL/MUTE/SOLO, true: PAN/DLY/REV */
    uint8_t      fx_subpage;       /* 0..4: FX 1/5..5/5 (5/5 = Auto-Bypass FX Mixer) */
    uint8_t      len_preset_idx;   /* 0..7 -> {4,8,12,16,24,32,48,64} */
    uint8_t      rand_density_pct; /* 10..100 (default 65) for SEQ-hold randomizer */
    uint32_t     rand_nonce;       /* monotonically incremented seed mixer */

    /* Live 27-Key CHOP state (active on CHOP_FX, MIXER, FX, LIVE pages) */
    uint32_t     chop_key_mask;
    uint8_t      chop_white;       /* 0..15 or 255 */
    uint8_t      chop_black;       /* 0..10 or 255 */

    /* Press-and-hold / combo + Circular Hold Ring state */
    bool         rec_held;
    bool         rec_hold_fired;
    uint32_t     rec_hold_ms;
    bool         glo_held;
    bool         glo_hold_fired;
    uint32_t     glo_hold_ms;
    bool         home_held;
    bool         home_hold_fired;
    uint32_t     home_hold_ms;
    bool         seq_held;
    bool         seq_hold_fired;
    uint32_t     seq_hold_ms;
    bool         arp_held;
    bool         arp_hold_fired;
    uint32_t     arp_hold_ms;
    bool         save_held;
    bool         save_hold_fired;
    uint32_t     save_hold_ms;
    bool         play_held;
    bool         play_hold_fired;
    uint32_t     play_hold_ms;
    bool         oct_minus_held;
    bool         oct_plus_held;
    bool         oct_combo_fired;

    md_hold_action_t active_hold;
    uint8_t          hold_pct;
    bool             hold_overlay_visible;

    /* Classic drum-machine black-key Page/Mute shift & recipe cursors */
    bool         page_mute_held;
    bool         page_mute_combo_used;
    uint8_t      track_recipe_idx[MD_NUM_TRACKS];
    uint8_t      track_var_idx[MD_NUM_TRACKS];

    /* Partial dirty-rect tracking for live playhead, meters & hold bar */
    uint8_t      last_play_step;
    uint8_t      last_play_part;
    bool         last_running;
    bool         last_fill_held;
    uint8_t      last_meter_px[MD_NUM_TRACKS];
    uint16_t     last_hold_bar_w;
    uint16_t     last_hold_bar_col;

    bool         needs_full_redraw;
    bool         anim_dirty;
    uint32_t     idle_ms;
    uint32_t     anim_frame;
    char         toast_msg[32];
    uint32_t     toast_ms;
} md_ui_t;

void md_gfx_init(md_gfx_t *g, uint16_t *fb);
void md_gfx_mark_dirty(md_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void md_gfx_clear_dirty(md_gfx_t *g);
void md_gfx_fill_rect(md_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void md_gfx_draw_rect(md_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void md_gfx_draw_circle_ring(md_gfx_t *g, int cx, int cy, int r, int thickness,
                             uint16_t pct_0_100, uint16_t fg, uint16_t bg);
void md_gfx_draw_text(md_gfx_t *g, uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);

void    md_ui_init(md_ui_t *ui, uint16_t *fb);
void    md_ui_set_page(md_ui_t *ui, md_ui_page_t page);
void    md_ui_toast(md_ui_t *ui, const char *msg);
void    md_ui_tick(md_ui_t *ui, uint32_t dt_ms);
void    md_ui_service(md_ui_t *ui, md_engine_t *eng, uint32_t dt_ms);
void    md_ui_on_key(md_ui_t *ui, md_engine_t *eng, uint16_t key_id, bool down);
void    md_ui_on_button(md_ui_t *ui, md_engine_t *eng, uint16_t btn_id, bool down);
void    md_ui_on_encoder(md_ui_t *ui, md_engine_t *eng, uint16_t enc_id, int16_t delta);
uint8_t md_ui_live_led(const md_ui_t *ui, unsigned raw_key);
uint8_t md_ui_btn_led(const md_ui_t *ui, const md_engine_t *eng, uint16_t norm_btn_id);
uint8_t md_ui_key_led(const md_ui_t *ui, const md_engine_t *eng, uint16_t raw_key);
void    md_ui_render(md_ui_t *ui, const md_engine_t *eng);

#ifdef __cplusplus
}
#endif

#endif /* MD_UI_H */
