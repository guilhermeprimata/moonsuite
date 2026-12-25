/* MOONLOFI v2.0 240x240 RGB565 UI — Cozy Midnight Rainy-Window Aesthetic
 * Preserves MoonLoFi's beloved Lo-Fi Cat wearing headphones in the rainy moonlit window,
 * steaming coffee mug, spinning cassette mascot, warm espresso/amber/coral/mint palette,
 * Circular Hold Ring, Live 4-Track Mixer, MAIN (BPM/SWING/STEPS/CHAOS), 5-Page Global FX
 * w/ Auto-Bypass Mini-Mixer, & 12 REC CHOP_FX + 27-Key Live CHOP Remix! */
#include "mlf/ui.h"
#include <stdio.h>
#include <string.h>

/* ==================== COZY MIDNIGHT RAINY-WINDOW RGB565 PALETTE ==================== */
#define C_BG       0x1063u /* Deep espresso midnight (#120E18) */
#define C_DARK     0x0842u /* Recessed night glass / meter bg */
#define C_PANEL    0x20E5u /* Warm walnut cassette deck */
#define C_HDR      0x2906u /* Cozy plum-walnut header bar */
#define C_LINE     0x41A9u /* Soft warm brass-slate divider */
#define C_AMBER    0xFDA9u /* Warm VFD amber (#FFB84D) */
#define C_GOLD     0xFE70u /* Soft incandescent moon gold */
#define C_CORAL    0xFB4Fu /* Cozy coral rose (#FF6B7A) */
#define C_MINT     0x5F18u /* Soft mint-teal (#5CE0C0) */
#define C_LAV      0xB4FFu /* Midnight rain lavender (#B59CFF) */
#define C_CREAM    0xF79Cu /* Warm cream white */
#define C_TAUPE    0x8BF0u /* Muted warm taupe */
#define C_SEL_BG   0x3147u /* Highlighted warm cocoa strip */

static const uint16_t k_trk_col[MLF_NUM_TRACKS] = {
    C_AMBER, /* 1:DRUMS */
    C_CORAL, /* 2:BASS  */
    C_MINT,  /* 3:CHORD */
    C_LAV    /* 4:LEAD  */
};

static const char *k_fx_names[5] = {
    "FILTER", "TAPE SAT", "DELAY", "REVERB", "FX MIX"
};
static const char *k_sat_modes[3] = { "TAPE", "12-B", "VNYL" };
static const char *k_dly_divs[5]  = { "1/16", "1/8 ", "3/16", "1/4 ", "1/8D" };

/* ==================== BELOVED COZY LO-FI CAT, RAINY WINDOW, COFFEE & CASSETTE ==================== */

static void draw_lofi_cat_head(mlf_gfx_t *g, int cx, int cy, uint32_t frame, int nod_y, bool happy, bool chop_glow)
{
    int hy = cy + nod_y;
    uint16_t band_c = chop_glow ? C_MINT : C_CORAL;
    uint16_t cup_c  = chop_glow ? C_GOLD : C_AMBER;

    /* Headphone band arcing over cat's head */
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 10), (uint16_t)(hy - 11), 20u, 2u, band_c);
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 11), (uint16_t)(hy - 9), 2u, 7u, band_c);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 9),  (uint16_t)(hy - 9), 2u, 7u, band_c);

    /* Pointy pixel cat ears */
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 8), (uint16_t)(hy - 9), 4u, 4u, C_CREAM);
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 7), (uint16_t)(hy - 8), 2u, 2u, C_CORAL);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 4), (uint16_t)(hy - 9), 4u, 4u, C_CREAM);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 5), (uint16_t)(hy - 8), 2u, 2u, C_CORAL);

    /* Rounded cat head + tabby stripes */
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 8), (uint16_t)(hy - 5), 16u, 11u, C_CREAM);
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 9), (uint16_t)(hy - 3), 18u, 7u, C_CREAM);
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 3), (uint16_t)(hy - 5), 2u, 2u, C_AMBER);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 1), (uint16_t)(hy - 5), 2u, 2u, C_AMBER);

    /* Cozy round headphone earcups */
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 12), (uint16_t)(hy - 3), 4u, 7u, cup_c);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 8),  (uint16_t)(hy - 3), 4u, 7u, cup_c);
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 11), (uint16_t)(hy - 2), 2u, 5u, band_c);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 9),  (uint16_t)(hy - 2), 2u, 5u, band_c);

    /* Blinking or blissful ^_^ eyes when Chords / Auto-Mix vibe! */
    bool blink = ((frame & 63u) == 0u || (frame & 63u) == 1u);
    if (blink || happy) {
        mlf_gfx_fill_rect(g, (uint16_t)(cx - 5), (uint16_t)hy, 3u, 1u, C_BG);
        mlf_gfx_fill_rect(g, (uint16_t)(cx + 2), (uint16_t)hy, 3u, 1u, C_BG);
        if (happy) {
            mlf_gfx_fill_rect(g, (uint16_t)(cx - 4), (uint16_t)(hy - 1), 1u, 1u, C_BG);
            mlf_gfx_fill_rect(g, (uint16_t)(cx + 3), (uint16_t)(hy - 1), 1u, 1u, C_BG);
        }
    } else {
        mlf_gfx_fill_rect(g, (uint16_t)(cx - 5), (uint16_t)(hy - 1), 3u, 3u, C_BG);
        mlf_gfx_fill_rect(g, (uint16_t)(cx + 2), (uint16_t)(hy - 1), 3u, 3u, C_BG);
        mlf_gfx_fill_rect(g, (uint16_t)(cx - 5), (uint16_t)(hy - 1), 1u, 1u, C_MINT);
        mlf_gfx_fill_rect(g, (uint16_t)(cx + 2), (uint16_t)(hy - 1), 1u, 1u, C_MINT);
    }

    /* Cute pink nose + tiny :3 mouth */
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 1), (uint16_t)(hy + 2), 2u, 1u, C_CORAL);
    mlf_gfx_fill_rect(g, (uint16_t)(cx - 2), (uint16_t)(hy + 3), 1u, 1u, C_TAUPE);
    mlf_gfx_fill_rect(g, (uint16_t)(cx + 1), (uint16_t)(hy + 3), 1u, 1u, C_TAUPE);
}

static void draw_cassette_icon(mlf_gfx_t *g, int x, int y, int w, int h, uint32_t frame, bool fast)
{
    mlf_gfx_fill_rect(g, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h, C_PANEL);
    mlf_gfx_draw_rect(g, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h, C_AMBER);
    mlf_gfx_fill_rect(g, (uint16_t)(x + 6), (uint16_t)(y + 5), (uint16_t)(w - 12), 10u, C_CORAL);

    int wx = x + 16, wy = y + 20, ww = w - 32, wh = h - 34;
    mlf_gfx_fill_rect(g, (uint16_t)wx, (uint16_t)wy, (uint16_t)ww, (uint16_t)wh, C_BG);
    mlf_gfx_draw_rect(g, (uint16_t)wx, (uint16_t)wy, (uint16_t)ww, (uint16_t)wh, C_TAUPE);

    int r = (wh > 28) ? 11 : 7;
    int cy = wy + wh / 2;
    int reels[2] = { wx + r + 8, wx + ww - r - 8 };
    int ph = (int)((fast ? frame : (frame >> 2)) & 3u);

    for (int i = 0; i < 2; ++i) {
        mlf_gfx_draw_circle(g, reels[i], cy, r, C_CREAM);
        mlf_gfx_draw_circle(g, reels[i], cy, r - 3, C_AMBER);
        int sp = r - 3;
        if (ph == 0 || ph == 2) {
            mlf_gfx_draw_line(g, reels[i] - sp, cy, reels[i] + sp, cy, C_AMBER);
            mlf_gfx_draw_line(g, reels[i], cy - sp, reels[i], cy + sp, C_AMBER);
        } else {
            int d = (sp * 7) / 10;
            mlf_gfx_draw_line(g, reels[i] - d, cy - d, reels[i] + d, cy + d, C_AMBER);
            mlf_gfx_draw_line(g, reels[i] - d, cy + d, reels[i] + d, cy - d, C_AMBER);
        }
    }
    mlf_gfx_fill_rect(g, (uint16_t)(x + w / 4), (uint16_t)(y + h - 10), (uint16_t)(w / 2), 8u, C_HDR);
    mlf_gfx_draw_rect(g, (uint16_t)(x + w / 4), (uint16_t)(y + h - 10), (uint16_t)(w / 2), 8u, C_TAUPE);
}

/* Compact Cozy Midnight Rainy-Window with Lo-Fi Cat + Steaming Coffee Mug (for Mixer & Track) */
static void draw_rainy_cat_box(mlf_gfx_t *g, uint16_t wx, uint16_t wy, uint16_t ww, uint16_t wh,
                               uint16_t af, float kick_pk, float chord_pk, bool auto_on, bool chop_on, bool playing)
{
    mlf_gfx_fill_rect(g, wx, wy, ww, wh, C_DARK);
    mlf_gfx_draw_rect(g, wx, wy, ww, wh, chop_on ? C_MINT : (auto_on ? C_CORAL : C_AMBER));

    /* Window pane cross-bars */
    mlf_gfx_fill_rect(g, (uint16_t)(wx + ww / 2u), (uint16_t)(wy + 1u), 1u, (uint16_t)(wh - 9u), C_LINE);
    mlf_gfx_fill_rect(g, (uint16_t)(wx + 1u), (uint16_t)(wy + wh / 2u - 3u), (uint16_t)(ww - 2u), 1u, C_LINE);

    /* Golden crescent moon in upper-left midnight sky */
    mlf_gfx_fill_circle(g, (int)wx + 13, (int)wy + 10, 5, C_GOLD);
    mlf_gfx_fill_circle(g, (int)wx + 15, (int)wy + 9,  4, C_DARK);

    /* Soft diagonal rain streaks */
    for (int r = 0; r < 5; ++r) {
        int rx = (int)wx + 5 + ((r * 17 + (int)af * 2) % ((int)ww - 10));
        int ry = (int)wy + 3 + ((r * 11 + (int)af * 3) % ((int)wh - 16));
        mlf_gfx_draw_line(g, rx, ry, rx - 2, ry + 5, (r & 1) ? C_MINT : C_LAV);
    }

    /* Warm wooden windowsill */
    mlf_gfx_fill_rect(g, (uint16_t)(wx + 1u), (uint16_t)(wy + wh - 8u), (uint16_t)(ww - 2u), 7u, C_HDR);
    mlf_gfx_fill_rect(g, (uint16_t)(wx + 1u), (uint16_t)(wy + wh - 8u), (uint16_t)(ww - 2u), 1u, C_TAUPE);

    /* Cat nodding to Kick, smiling ^_^ on Chords/Auto-Mix, glowing earcups on CHOP! */
    int nod = (kick_pk > 0.22f) ? 2 : ((playing && ((af >> 2) & 1u)) ? 1 : 0);
    int cat_x = (int)wx + 28;
    int cat_y = (int)wy + (int)wh - 17;

    /* Swaying cat tail */
    static const int8_t tail_dx[4] = { -3, -1, 2, -1 };
    int tx = cat_x - 10 + tail_dx[(af >> 2) & 3u];
    mlf_gfx_draw_line(g, cat_x - 6, cat_y + 8, tx, cat_y + 1, C_AMBER);
    /* Chubby body + paws */
    mlf_gfx_fill_rect(g, (uint16_t)(cat_x - 7), (uint16_t)(cat_y + 2), 14u, 8u, C_CREAM);
    mlf_gfx_fill_rect(g, (uint16_t)(cat_x - 5), (uint16_t)(cat_y + 8), 3u, 2u, C_AMBER);
    mlf_gfx_fill_rect(g, (uint16_t)(cat_x + 2), (uint16_t)(cat_y + 8), 3u, 2u, C_AMBER);

    draw_lofi_cat_head(g, cat_x, cat_y - 2, af, nod, (chord_pk > 0.14f || auto_on), chop_on);

    /* Steaming coral coffee mug on right side of windowsill */
    if (ww >= 70u) {
        uint16_t mx = (uint16_t)(wx + ww - 20u);
        uint16_t my = (uint16_t)(wy + wh - 17u);
        mlf_gfx_fill_rect(g, mx, my, 12u, 10u, C_CORAL);
        mlf_gfx_draw_rect(g, mx, my, 12u, 10u, C_CREAM);
        mlf_gfx_draw_rect(g, (uint16_t)(mx + 11u), (uint16_t)(my + 2u), 3u, 5u, C_CREAM);
        /* Rising animated coffee steam wisps */
        for (int s = 0; s < 3; ++s) {
            int sy = (int)my - 3 - (((int)af + s * 3) % 9);
            int sx = (int)mx + 2 + s * 3 + ((((int)af >> 1) + s) & 1);
            if (sy > (int)wy + 4) {
                mlf_gfx_fill_rect(g, (uint16_t)sx, (uint16_t)sy, 2u, 2u, (s == 1) ? C_CREAM : C_TAUPE);
            }
        }
    }

    /* Floating musical note when playing / Auto-Mix */
    if (playing || auto_on || chord_pk > 0.12f) {
        int ny = (int)wy + 14 - (int)(af % 9u);
        int nx = cat_x + 15 + (((af >> 2) & 1u) ? 2 : 0);
        if (ny > (int)wy + 3 && nx < (int)(wx + ww - 8u)) {
            uint16_t ncol = chop_on ? C_MINT : (auto_on ? C_CORAL : C_AMBER);
            mlf_gfx_fill_rect(g, (uint16_t)nx, (uint16_t)(ny + 3), 3u, 2u, ncol);
            mlf_gfx_fill_rect(g, (uint16_t)(nx + 2), (uint16_t)ny, 1u, 5u, ncol);
            mlf_gfx_fill_rect(g, (uint16_t)(nx + 3), (uint16_t)ny, 2u, 2u, ncol);
        }
    }
}

/* ==================== UI STATE HELPERS ==================== */

void mlf_ui_toast(mlf_ui_t *ui, const char *msg)
{
    if (!ui || !msg) return;
    snprintf(ui->toast, sizeof(ui->toast), "%s", msg);
    ui->toast_ms = 1400u;
    ui->needs_full_redraw = true;
}

void mlf_ui_set_page(mlf_ui_t *ui, mlf_ui_page_t page)
{
    if (!ui || page >= MLF_PAGE_COUNT) return;
    ui->idle_ms = 0u;
    if (ui->page != page) {
        ui->page = page;
        ui->last_play_step = 255u;
        ui->needs_full_redraw = true;
    }
}

static bool wake_if_splash_or_saver(mlf_ui_t *ui)
{
    ui->idle_ms = 0u;
    if (ui->page == MLF_PAGE_SPLASH) {
        ui->page = MLF_PAGE_MIXER;
        ui->needs_full_redraw = true;
        return true;
    }
    if (ui->page == MLF_PAGE_SCREENSAVER) {
        ui->page = (ui->prev_page < MLF_PAGE_SCREENSAVER) ? ui->prev_page : MLF_PAGE_MIXER;
        ui->needs_full_redraw = true;
        return true;
    }
    return false;
}

static uint8_t current_play_step(const mlf_engine_t *eng, uint8_t trk)
{
    if (!eng->seq.playing) return 255u;
    uint8_t len = eng->project.tracks[trk].length;
    if (len < 4u || len > MLF_MAX_STEPS) len = 16u;
    return (uint8_t)((eng->seq.step_idx[trk] + len - 1u) % len);
}

void mlf_ui_init(mlf_ui_t *ui, uint16_t *fb)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    mlf_gfx_init(&ui->gfx, fb);
    ui->page = MLF_PAGE_SPLASH;
    ui->prev_page = MLF_PAGE_MIXER;
    ui->selected_track = MLF_TRK_CHORD;
    ui->needs_full_redraw = true;
    ui->last_play_step = 255u;
    ui->chop_white = 255u;
    ui->chop_black = 255u;
}

/* ==================== CIRCULAR HOLD RING ACTIONS ==================== */

static void execute_hold_action(mlf_ui_t *ui, mlf_engine_t *eng, mlf_hold_action_t act)
{
    switch (act) {
    case MLF_HOLD_CHOP_ALL_100:
        for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
            eng->project.tracks[t].chop_mix = 100u;
        }
        eng->dirty_gen++;
        ui->page = MLF_PAGE_CHOP;
        mlf_ui_toast(ui, "ALL CHOP MIX: 100%!");
        break;
    case MLF_HOLD_NEW_FULL_BEAT:
        mlf_gen_full_beat(&eng->project, &eng->rng);
        mlf_analyze_harmony(&eng->project, &eng->harmony);
        mlf_engine_sync_params(eng);
        eng->dirty_gen++;
        mlf_ui_toast(ui, "NEW COZY LO-FI BEAT!");
        break;
    case MLF_HOLD_NEW_PRESET_T1:
    case MLF_HOLD_NEW_PRESET_T2:
    case MLF_HOLD_NEW_PRESET_T3:
    case MLF_HOLD_NEW_PRESET_T4: {
        uint8_t t = (uint8_t)(act - MLF_HOLD_NEW_PRESET_T1);
        ui->selected_track = t;
        mlf_gen_new_track_preset(&eng->project, t, &eng->rng);
        eng->dirty_gen++;
        char buf[32];
        snprintf(buf, sizeof(buf), "T%u:%s", (unsigned)(t + 1u),
                 mlf_preset_name(t, eng->project.tracks[t].preset));
        mlf_ui_toast(ui, buf);
        break;
    }
    case MLF_HOLD_OPEN_MAIN:
        ui->page = MLF_PAGE_MAIN;
        ui->needs_full_redraw = true;
        break;
    case MLF_HOLD_SAVE_FLASH:
        ui->manual_save_req = true;
        mlf_ui_toast(ui, "SAVING TO FLASH...");
        break;
    default:
        break;
    }
}

void mlf_ui_service(mlf_ui_t *ui, mlf_engine_t *eng, uint32_t dt_ms)
{
    if (!ui || !eng) return;

    if (ui->toast_ms > 0u) {
        if (dt_ms >= ui->toast_ms) {
            ui->toast_ms = 0u;
            ui->toast[0] = '\0';
            ui->needs_full_redraw = true;
        } else {
            ui->toast_ms = (uint16_t)(ui->toast_ms - dt_ms);
        }
    }

    ui->anim_ms += dt_ms;
    if (ui->anim_ms >= 100u) {
        ui->anim_ms = 0u;
        ui->anim_frame++;
        ui->anim_dirty = true;
    }

    if (ui->page != MLF_PAGE_SPLASH && ui->page != MLF_PAGE_SCREENSAVER && ui->active_hold == MLF_HOLD_NONE) {
        ui->idle_ms += dt_ms;
        if (ui->idle_ms >= 20000u) {
            ui->prev_page = ui->page;
            ui->page = MLF_PAGE_SCREENSAVER;
            ui->needs_full_redraw = true;
        }
    }

    /* Button hold progress tracking -> Circular Hold Ring */
    mlf_hold_action_t cur_act = MLF_HOLD_NONE;
    uint16_t cur_ms = 0u;
    uint16_t threshold_ms = 850u;

    for (uint16_t b = 0u; b < MLF_BTN_COUNT; ++b) {
        if (!ui->btn_down[b] || ui->btn_hold_fired[b]) continue;
        ui->btn_hold_ms[b] = (uint16_t)((ui->btn_hold_ms[b] + dt_ms > 5000u) ? 5000u : (ui->btn_hold_ms[b] + dt_ms));

        mlf_hold_action_t act = MLF_HOLD_NONE;
        uint16_t thr = 850u;
        switch (b) {
        case MLF_BTN_REC:       act = MLF_HOLD_CHOP_ALL_100;  thr = 800u; break;
        case MLF_BTN_GLO:       act = MLF_HOLD_NEW_FULL_BEAT; thr = 900u; break;
        case MLF_BTN_HOME:      act = MLF_HOLD_OPEN_MAIN;     thr = 450u; break;
        case MLF_BTN_SAVE:      act = MLF_HOLD_NEW_PRESET_T1; thr = 750u; break;
        case MLF_BTN_ARP:       act = MLF_HOLD_NEW_PRESET_T2; thr = 750u; break;
        case MLF_BTN_SEQ:       act = MLF_HOLD_NEW_PRESET_T3; thr = 750u; break;
        case MLF_BTN_PLAY:      act = MLF_HOLD_NEW_PRESET_T4; thr = 750u; break;
        case MLF_BTN_OCT_MINUS: act = MLF_HOLD_SAVE_FLASH;    thr = 700u; break;
        default: break;
        }

        if (act != MLF_HOLD_NONE && ui->btn_hold_ms[b] >= 180u) {
            cur_act = act;
            cur_ms = ui->btn_hold_ms[b];
            threshold_ms = thr;
            if (cur_ms >= thr) {
                ui->btn_hold_fired[b] = true;
                ui->active_hold = MLF_HOLD_NONE;
                ui->hold_pct = 0u;
                ui->hold_overlay_visible = false;
                execute_hold_action(ui, eng, act);
                ui->needs_full_redraw = true;
                return;
            }
        }
    }

    if (cur_act != MLF_HOLD_NONE) {
        uint8_t pct = (uint8_t)(((uint32_t)(cur_ms - 180u) * 100u) / (uint32_t)(threshold_ms - 180u));
        if (pct > 100u) pct = 100u;
        ui->active_hold = cur_act;
        ui->hold_pct = pct;
        ui->hold_overlay_visible = true;
        ui->anim_dirty = true;
    } else if (ui->hold_overlay_visible) {
        ui->active_hold = MLF_HOLD_NONE;
        ui->hold_pct = 0u;
        ui->hold_overlay_visible = false;
        ui->needs_full_redraw = true;
    }
}

/* ==================== EXACT UNIFIED PANEL BUTTONS (1..12 + OCT-/OCT+) ==================== */

void mlf_ui_on_button(mlf_ui_t *ui, mlf_engine_t *eng, uint16_t btn_id, bool pressed)
{
    if (!ui || !eng || btn_id >= MLF_BTN_COUNT) return;
    if (pressed && wake_if_splash_or_saver(ui)) {
        if (btn_id != MLF_BTN_OCT_PLUS) return;
    }
    ui->idle_ms = 0u;

    if (pressed) {
        ui->btn_down[btn_id] = true;
        ui->btn_hold_ms[btn_id] = 0u;
        ui->btn_hold_fired[btn_id] = false;

        switch (btn_id) {
        case MLF_BTN_OCT_PLUS: /* PLAY / STOP */
            (void)mlf_engine_post_play_toggle(eng);
            ui->needs_full_redraw = true;
            break;

        case MLF_BTN_FX: /* 1 FX: 5-page Global FX */
            if (ui->page == MLF_PAGE_FX) {
                ui->fx_subpage = (uint8_t)((ui->fx_subpage + 1u) % 5u);
            } else {
                ui->page = MLF_PAGE_FX;
            }
            ui->needs_full_redraw = true;
            break;

        case MLF_BTN_SEL:  /* 2 SEL: Harmony-locked Pattern variation Track 1 (Drums) */
        case MLF_BTN_ENV:  /* 3 ENV: Harmony-locked Pattern variation Track 2 (Bass) */
        case MLF_BTN_LFO:  /* 4 LFO: Harmony-locked Pattern variation Track 3 (Chords) */
        case MLF_BTN_EDIT: { /* 5 EDIT: Harmony-locked Pattern variation Track 4 (Lead) */
            uint8_t t = (uint8_t)(btn_id - MLF_BTN_SEL);
            ui->selected_track = t;
            mlf_gen_vary_track_pattern(&eng->project, t, &eng->rng);
            mlf_analyze_harmony(&eng->project, &eng->harmony);
            eng->dirty_gen++;
            char buf[32];
            snprintf(buf, sizeof(buf), "VARY %s (%s %s)",
                     mlf_track_short(t),
                     mlf_note_name_pc(eng->harmony.root_pc),
                     mlf_scale_short(eng->harmony.scale));
            mlf_ui_toast(ui, buf);
            break;
        }
        default:
            break;
        }
        return;
    }

    if (!ui->btn_down[btn_id]) return;
    bool fired = ui->btn_hold_fired[btn_id];
    ui->btn_down[btn_id] = false;
    ui->btn_hold_ms[btn_id] = 0u;
    ui->btn_hold_fired[btn_id] = false;
    if (fired) return;

    switch (btn_id) {
    case MLF_BTN_HOME: /* 7 HOME Tap: Live 4-Track Mixer */
        ui->page = (ui->page == MLF_PAGE_MIXER) ? MLF_PAGE_TRACK : MLF_PAGE_MIXER;
        ui->needs_full_redraw = true;
        break;

    case MLF_BTN_GLO: { /* 6 GLO Tap: Cozy Tape Auto-Mix ON/OFF (starts from existing beat!) */
        bool next = (eng->project.auto_mode == 0u);
        mlf_automix_set_active(&eng->seq.automix, &eng->project, next);
        mlf_ui_toast(ui, next ? "AUTO-MIX ON (TAP GLO:OFF)" : "AUTO-MIX: OFF");
        break;
    }

    case MLF_BTN_REC: /* 12 REC Tap: CHOP_FX 4-Track Chop Mix Mixer */
        ui->page = (ui->page == MLF_PAGE_CHOP) ? MLF_PAGE_MIXER : MLF_PAGE_CHOP;
        ui->needs_full_redraw = true;
        break;

    case MLF_BTN_SAVE: /* 8 SAVE Tap: Toggle Mute Track 1 */
    case MLF_BTN_ARP:  /* 9 ARP Tap: Toggle Mute Track 2 */
    case MLF_BTN_SEQ:  /* 10 SEQ Tap: Toggle Mute Track 3 */
    case MLF_BTN_PLAY: { /* 11 PLAY Tap: Toggle Mute Track 4 */
        uint8_t t = (uint8_t)(btn_id - MLF_BTN_SAVE);
        eng->project.tracks[t].mute ^= 1u;
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        char buf[32];
        snprintf(buf, sizeof(buf), "%s %s",
                 eng->project.tracks[t].mute ? "MUTE" : "UNMUTE",
                 mlf_track_short(t));
        mlf_ui_toast(ui, buf);
        break;
    }

    case MLF_BTN_OCT_MINUS: { /* OCT- Tap: MIXER <-> TRACK or step page */
        if (ui->page != MLF_PAGE_TRACK) {
            ui->page = MLF_PAGE_TRACK;
        } else {
            uint8_t len = eng->project.tracks[ui->selected_track].length;
            uint8_t pages = (uint8_t)((len + 15u) / 16u);
            if (pages <= 1u) {
                ui->page = MLF_PAGE_MIXER;
            } else {
                ui->step_page = (uint8_t)((ui->step_page + 1u) % pages);
            }
        }
        ui->needs_full_redraw = true;
        break;
    }

    default:
        break;
    }
}

/* ==================== 27-KEY LIVE CHOP REMIX HANDLER ==================== */

void mlf_ui_on_key(mlf_ui_t *ui, mlf_engine_t *eng, uint16_t key_id, bool pressed)
{
    if (!ui || !eng || key_id >= 27u) return;
    if (pressed && wake_if_splash_or_saver(ui)) return;
    ui->idle_ms = 0u;

    if (pressed) ui->chop_key_mask |= (1u << key_id);
    else         ui->chop_key_mask &= ~(1u << key_id);

    int8_t wi = mlf_key_to_white_idx(key_id);
    int8_t bi = mlf_key_to_black_idx(key_id);

    if (pressed) {
        if (wi >= 0) ui->chop_white = (uint8_t)wi;
        if (bi >= 0) ui->chop_black = (uint8_t)bi;
    } else {
        if (wi >= 0 && ui->chop_white == (uint8_t)wi) {
            ui->chop_white = 255u;
            for (uint16_t k = 0u; k < 27u; ++k) {
                if ((ui->chop_key_mask & (1u << k)) && mlf_key_to_white_idx(k) >= 0) {
                    ui->chop_white = (uint8_t)mlf_key_to_white_idx(k);
                }
            }
        }
        if (bi >= 0 && ui->chop_black == (uint8_t)bi) {
            ui->chop_black = 255u;
            for (uint16_t k = 0u; k < 27u; ++k) {
                if ((ui->chop_key_mask & (1u << k)) && mlf_key_to_black_idx(k) >= 0) {
                    ui->chop_black = (uint8_t)mlf_key_to_black_idx(k);
                }
            }
        }
    }

    (void)mlf_engine_post_chop_keys(eng, ui->chop_key_mask, ui->chop_white, ui->chop_black);
    ui->needs_full_redraw = true;
}

/* ==================== 7 ENCODERS HANDLER ==================== */

static uint8_t clamp_u8(int v, int lo, int hi)
{
    if (v < lo) return (uint8_t)lo;
    if (v > hi) return (uint8_t)hi;
    return (uint8_t)v;
}

void mlf_ui_on_encoder(mlf_ui_t *ui, mlf_engine_t *eng, uint16_t enc_id, int16_t delta)
{
    if (!ui || !eng || delta == 0) return;
    if (wake_if_splash_or_saver(ui)) return;
    ui->idle_ms = 0u;

    uint8_t trk = ui->selected_track % MLF_NUM_TRACKS;
    int dir = (delta > 0) ? 1 : -1;
    int step4 = delta * 4;

    if (enc_id == MLF_ENC_SELECT) {
        if (ui->page == MLF_PAGE_FX) {
            ui->fx_subpage = (uint8_t)(((int)ui->fx_subpage + dir + 5) % 5);
        } else {
            ui->selected_track = (uint8_t)(((int)ui->selected_track + dir + (int)MLF_NUM_TRACKS) % (int)MLF_NUM_TRACKS);
        }
        ui->needs_full_redraw = true;
        return;
    }

    if (enc_id == MLF_ENC_PRESETS) {
        if (ui->page == MLF_PAGE_MIXER) {
            eng->project.tracks[trk].solo = (delta > 0) ? 1u : 0u;
        } else {
            mlf_track_cfg_t *tc = &eng->project.tracks[trk];
            tc->preset = (uint8_t)(((int)tc->preset + dir + (int)MLF_NUM_PRESETS) % (int)MLF_NUM_PRESETS);
            mlf_preset_defaults(trk, tc->preset, tc->p);
        }
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (enc_id == MLF_ENC_ALGORITHM) {
        if (ui->page == MLF_PAGE_MIXER) {
            eng->project.tracks[trk].mute = (delta > 0) ? 1u : 0u;
        } else {
            eng->project.style = (uint8_t)(((int)eng->project.style + dir + (int)MLF_STYLE_COUNT) % (int)MLF_STYLE_COUNT);
        }
        ui->needs_full_redraw = true;
        return;
    }

    if (enc_id >= 4u) return;

    if (ui->page == MLF_PAGE_CHOP) {
        eng->project.tracks[enc_id].chop_mix = clamp_u8((int)eng->project.tracks[enc_id].chop_mix + step4, 0, 100);
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MLF_PAGE_MIXER) {
        eng->project.tracks[enc_id].volume = clamp_u8((int)eng->project.tracks[enc_id].volume + step4, 0, 100);
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MLF_PAGE_MAIN) {
        if (enc_id == MLF_ENC_K1) {
            eng->project.bpm = clamp_u8((int)eng->project.bpm + delta * 2, 60, 140);
            mlf_engine_sync_params(eng);
        } else if (enc_id == MLF_ENC_K2) {
            eng->project.swing = clamp_u8((int)eng->project.swing + delta, 50, 75);
            mlf_engine_sync_params(eng);
        } else if (enc_id == MLF_ENC_K3) {
            int idx = 3;
            uint8_t cur = eng->project.tracks[trk].length;
            for (int i = 0; i < (int)MLF_NUM_STEP_LENGTHS; ++i) {
                if (k_mlf_step_lengths[i] == cur) { idx = i; break; }
            }
            idx += dir;
            if (idx < 0) idx = 0;
            if (idx >= (int)MLF_NUM_STEP_LENGTHS) idx = (int)MLF_NUM_STEP_LENGTHS - 1;
            uint8_t nl = k_mlf_step_lengths[idx];
            for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) eng->project.tracks[t].length = nl;
            ui->step_page = 0u;
        } else {
            eng->project.chaos = clamp_u8((int)eng->project.chaos + step4, 0, 100);
        }
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MLF_PAGE_FX) {
        mlf_fx_cfg_t *fx = &eng->project.fx;
        switch (ui->fx_subpage) {
        case 0u: /* FX 1/5 FILTER */
            if (enc_id == 0u) fx->flt_cutoff = clamp_u8((int)fx->flt_cutoff + step4, 0, 100);
            else if (enc_id == 1u) fx->flt_res = clamp_u8((int)fx->flt_res + step4, 0, 100);
            else if (enc_id == 2u) fx->flt_tone = clamp_u8((int)fx->flt_tone + step4, 0, 100);
            else fx->flt_mix = clamp_u8((int)fx->flt_mix + step4, 0, 100);
            break;
        case 1u: /* FX 2/5 TAPE SAT */
            if (enc_id == 0u) fx->sat_drive = clamp_u8((int)fx->sat_drive + step4, 0, 100);
            else if (enc_id == 1u) fx->sat_mode = (uint8_t)(((int)fx->sat_mode + dir + 3) % 3);
            else if (enc_id == 2u) fx->sat_color = clamp_u8((int)fx->sat_color + step4, 0, 100);
            else fx->sat_mix = clamp_u8((int)fx->sat_mix + step4, 0, 100);
            break;
        case 2u: /* FX 3/5 DELAY */
            if (enc_id == 0u) fx->dly_div = (uint8_t)(((int)fx->dly_div + dir + 5) % 5);
            else if (enc_id == 1u) fx->dly_fb = clamp_u8((int)fx->dly_fb + step4, 0, 88);
            else if (enc_id == 2u) fx->dly_tone = clamp_u8((int)fx->dly_tone + step4, 0, 100);
            else fx->dly_mix = clamp_u8((int)fx->dly_mix + step4, 0, 100);
            break;
        case 3u: /* FX 4/5 REVERB */
            if (enc_id == 0u) fx->rev_decay = clamp_u8((int)fx->rev_decay + step4, 0, 100);
            else if (enc_id == 1u) fx->rev_damp = clamp_u8((int)fx->rev_damp + step4, 0, 100);
            else if (enc_id == 2u) fx->rev_size = clamp_u8((int)fx->rev_size + step4, 0, 100);
            else fx->rev_mix = clamp_u8((int)fx->rev_mix + step4, 0, 100);
            break;
        default: /* FX 5/5 FX MINI-MIXER (0% = auto-bypass OFF) */
            if (enc_id == 0u) fx->flt_mix = clamp_u8((int)fx->flt_mix + step4, 0, 100);
            else if (enc_id == 1u) fx->sat_mix = clamp_u8((int)fx->sat_mix + step4, 0, 100);
            else if (enc_id == 2u) fx->dly_mix = clamp_u8((int)fx->dly_mix + step4, 0, 100);
            else fx->rev_mix = clamp_u8((int)fx->rev_mix + step4, 0, 100);
            break;
        }
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    /* TRACK page: K1..K4 = 4 timbre macros of selected track */
    eng->project.tracks[trk].p[enc_id] = clamp_u8((int)eng->project.tracks[trk].p[enc_id] + step4, 0, 100);
    eng->dirty_gen++;
    ui->needs_full_redraw = true;
}

/* ==================== RENDERING (COZY MIDNIGHT RAINY-WINDOW) ==================== */

static void draw_top_header(mlf_gfx_t *g, const mlf_engine_t *eng, const char *title, const char *right_tag)
{
    uint16_t hbg = eng->project.auto_mode ? 0x4107u : C_HDR;
    mlf_gfx_fill_rect(g, 0u, 0u, MLF_UI_W, 20u, hbg);
    mlf_gfx_fill_rect(g, 0u, 19u, MLF_UI_W, 1u, eng->project.auto_mode ? C_CORAL : C_AMBER);

    mlf_gfx_draw_text(g, 6u, 6u, title, C_AMBER, hbg, 1u);

    char mid[20];
    snprintf(mid, sizeof(mid), "%u %s %s",
             (unsigned)eng->project.bpm,
             mlf_note_name_pc(eng->harmony.root_pc),
             mlf_scale_short(eng->harmony.scale));
    mlf_gfx_draw_text(g, 82u, 6u, mid, C_CREAM, hbg, 1u);

    if (right_tag) {
        mlf_gfx_draw_text(g, 184u, 6u, right_tag, C_MINT, hbg, 1u);
    } else {
        uint16_t badge_c = eng->project.auto_mode ? C_CORAL : (eng->seq.playing ? C_MINT : C_PANEL);
        uint16_t badge_fg = (eng->project.auto_mode || eng->seq.playing) ? C_BG : C_TAUPE;
        const char *st = eng->project.auto_mode ? mlf_automix_phase_short(eng->seq.automix.phase)
                       : (eng->seq.playing ? "PLAY" : "STOP");
        mlf_gfx_fill_rect(g, 198u, 4u, 36u, 12u, badge_c);
        mlf_gfx_draw_text(g, 204u, 6u, st, badge_fg, badge_c, 1u);
    }
}

static void draw_footer(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng, const char *hint)
{
    mlf_gfx_fill_rect(g, 0u, 222u, MLF_UI_W, 18u, C_HDR);
    mlf_gfx_fill_rect(g, 0u, 222u, MLF_UI_W, 1u, C_LINE);
    if (ui->chop_white < 16u || ui->chop_black < 11u) {
        char cbuf[36];
        if (ui->chop_white < 16u && ui->chop_black < 11u) {
            snprintf(cbuf, sizeof(cbuf), "CHOP:%s + %s",
                     mlf_chop_white_name(ui->chop_white), mlf_chop_black_name(ui->chop_black));
        } else if (ui->chop_white < 16u) {
            snprintf(cbuf, sizeof(cbuf), "CHOP LIVE: %s", mlf_chop_white_name(ui->chop_white));
        } else {
            snprintf(cbuf, sizeof(cbuf), "CHOP FX: %s", mlf_chop_black_name(ui->chop_black));
        }
        mlf_gfx_fill_rect(g, 3u, 224u, 234u, 14u, C_AMBER);
        mlf_gfx_draw_text(g, 8u, 227u, cbuf, C_BG, C_AMBER, 1u);
    } else if (ui->toast_ms > 0u && ui->toast[0]) {
        mlf_gfx_fill_rect(g, 3u, 224u, 234u, 14u, C_CORAL);
        mlf_gfx_draw_text(g, 8u, 227u, ui->toast, C_BG, C_CORAL, 1u);
    } else if (eng && eng->project.auto_mode) {
        char abuf[38];
        snprintf(abuf, sizeof(abuf), "AUTO-MIX [%02u/16 %s] GLO:EXIT",
                 (unsigned)((eng->seq.automix.bar_count & 15u) + 1u),
                 mlf_automix_phase_short(eng->seq.automix.phase));
        mlf_gfx_fill_rect(g, 3u, 224u, 234u, 14u, C_AMBER);
        mlf_gfx_draw_text(g, 6u, 227u, abuf, C_BG, C_AMBER, 1u);
    } else {
        mlf_gfx_fill_rect(g, 3u, 224u, 234u, 14u, C_DARK);
        mlf_gfx_draw_text(g, 6u, 227u, hint, C_MINT, C_DARK, 1u);
    }
}

static void draw_hold_ring_modal(mlf_gfx_t *g, const mlf_ui_t *ui)
{
    if (!ui->hold_overlay_visible || ui->active_hold == MLF_HOLD_NONE) return;
    const char *title = "CONFIRM";
    const char *sub   = "HOLDING...";
    uint16_t ring_c   = C_AMBER;
    switch (ui->active_hold) {
    case MLF_HOLD_CHOP_ALL_100:  title = "CHOP MIX"; sub = "ALL CHOP 100%"; ring_c = C_MINT;  break;
    case MLF_HOLD_NEW_FULL_BEAT: title = "LO-FI GEN"; sub = "NEW COZY BEAT"; ring_c = C_CORAL; break;
    case MLF_HOLD_NEW_PRESET_T1: title = "DRUM KIT"; sub = "NEW T1 KIT";    ring_c = C_AMBER; break;
    case MLF_HOLD_NEW_PRESET_T2: title = "LO-FI BAS"; sub = "NEW T2 BASS";   ring_c = C_CORAL; break;
    case MLF_HOLD_NEW_PRESET_T3: title = "JAZZ KEYS"; sub = "NEW T3 CHORD";  ring_c = C_MINT;  break;
    case MLF_HOLD_NEW_PRESET_T4: title = "TEXTURE";  sub = "NEW T4 LEAD";   ring_c = C_LAV;   break;
    case MLF_HOLD_OPEN_MAIN:     title = "MAIN CTL"; sub = "OPEN MAIN";     ring_c = C_GOLD;  break;
    case MLF_HOLD_SAVE_FLASH:    title = "STORAGE";  sub = "SAVE FLASH";    ring_c = C_MINT;  break;
    default: break;
    }
    mlf_gfx_draw_panel(g, 52u, 62u, 136u, 118u, C_PANEL, ring_c);
    mlf_gfx_fill_rect(g, 54u, 64u, 132u, 14u, C_HDR);
    mlf_gfx_draw_text(g, 84u, 67u, title, C_CREAM, C_HDR, 1u);
    mlf_gfx_draw_circle_ring(g, 120, 118, 26, 4, ui->hold_pct, ring_c, C_DARK);
    char pbuf[8];
    snprintf(pbuf, sizeof(pbuf), "%u%%", (unsigned)ui->hold_pct);
    mlf_gfx_draw_text(g, 108u, 115u, pbuf, C_CREAM, C_PANEL, 1u);
    mlf_gfx_draw_text(g, 76u, 160u, sub, C_AMBER, C_PANEL, 1u);
}

static void draw_mixer_vu_bar(mlf_gfx_t *g, uint8_t trk, uint8_t vu_px)
{
    uint16_t sx = (uint16_t)(8u + trk * 57u);
    uint16_t vx = (uint16_t)(sx + 38u);
    uint16_t vy = 48u;
    uint16_t vh = 76u;
    if (vu_px > vh) vu_px = (uint8_t)vh;
    mlf_gfx_fill_rect(g, vx, vy, 9u, vh, C_DARK);
    if (vu_px > 0u) {
        uint16_t fill_y = (uint16_t)(vy + vh - vu_px);
        uint16_t col = (vu_px > 60u) ? C_CORAL : ((vu_px > 40u) ? C_AMBER : C_MINT);
        mlf_gfx_fill_rect(g, (uint16_t)(vx + 1u), fill_y, 7u, vu_px, col);
    }
}

static void render_mixer_page(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng)
{
    draw_top_header(g, eng, "MOONLOFI", NULL);

    /* 4 Cozy Vertical Performance Strips (1:DRM, 2:BAS, 3:CRD, 4:TEX) */
    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        const mlf_track_cfg_t *tc = &eng->project.tracks[t];
        bool sel = (t == ui->selected_track);
        uint16_t sx = (uint16_t)(8u + t * 57u);
        uint16_t sy = 24u;
        uint16_t sw = 53u;
        uint16_t sh = 140u;

        uint16_t body_bg = sel ? C_SEL_BG : C_PANEL;
        mlf_gfx_draw_panel(g, sx, sy, sw, sh, body_bg, sel ? k_trk_col[t] : C_LINE);

        /* Channel header pill */
        uint16_t pill_bg = sel ? k_trk_col[t] : C_HDR;
        mlf_gfx_fill_rect(g, (uint16_t)(sx + 3u), (uint16_t)(sy + 3u), (uint16_t)(sw - 6u), 13u, pill_bg);
        char lbl[8];
        snprintf(lbl, sizeof(lbl), "%u:%s", (unsigned)(t + 1u), mlf_track_short(t));
        mlf_gfx_draw_text(g, (uint16_t)(sx + 6u), (uint16_t)(sy + 6u), lbl,
                          sel ? C_BG : C_CREAM, pill_bg, 1u);

        /* Volume fader track + VU meter */
        uint16_t fy = 48u, fh = 76u;
        mlf_gfx_draw_panel(g, (uint16_t)(sx + 7u), fy, 26u, fh, C_DARK, C_LINE);
        uint16_t fill_h = (uint16_t)(((uint32_t)tc->volume * (fh - 4u)) / 100u);
        if (fill_h > 0u) {
            uint16_t fc = tc->mute ? C_TAUPE : k_trk_col[t];
            mlf_gfx_fill_rect(g, (uint16_t)(sx + 9u), (uint16_t)(fy + fh - 2u - fill_h), 22u, fill_h, fc);
        }
        uint16_t cap_y = (uint16_t)(fy + fh - 6u - (((uint32_t)tc->volume * (fh - 10u)) / 100u));
        mlf_gfx_draw_panel(g, (uint16_t)(sx + 5u), cap_y, 30u, 6u, C_CREAM, C_BG);

        uint8_t vu_px = (uint8_t)(mlf_clampf(eng->mixer.peak[t], 0.0f, 1.0f) * 74.0f);
        draw_mixer_vu_bar(g, t, vu_px);

        char vbuf[8];
        snprintf(vbuf, sizeof(vbuf), "%3u", (unsigned)tc->volume);
        mlf_gfx_draw_text(g, (uint16_t)(sx + 6u), 129u, vbuf, C_CREAM, body_bg, 1u);

        /* MUTE / SOLO badges */
        uint16_t mc = tc->mute ? C_CORAL : C_DARK;
        uint16_t sc = tc->solo ? C_MINT  : C_DARK;
        mlf_gfx_fill_rect(g, (uint16_t)(sx + 5u),  144u, 18u, 12u, mc);
        mlf_gfx_draw_text(g, (uint16_t)(sx + 11u), 146u, "M", tc->mute ? C_BG : C_TAUPE, mc, 1u);
        mlf_gfx_fill_rect(g, (uint16_t)(sx + 28u), 144u, 18u, 12u, sc);
        mlf_gfx_draw_text(g, (uint16_t)(sx + 34u), 146u, "S", tc->solo ? C_BG : C_TAUPE, sc, 1u);
    }

    /* Bottom Cozy Cockpit: Rainy Moonlit Window w/ Lo-Fi Cat & Coffee Mug + Preset/Style Telemetry */
    mlf_gfx_draw_panel(g, 8u, 168u, 224u, 50u, C_PANEL, C_LINE);
    draw_rainy_cat_box(g, 11u, 171u, 82u, 44u, ui->anim_frame,
                       eng->mixer.peak[MLF_TRK_DRUMS], eng->mixer.peak[MLF_TRK_CHORD],
                       eng->project.auto_mode != 0u, ui->chop_key_mask != 0u, eng->seq.playing);

    uint8_t st = ui->selected_track % MLF_NUM_TRACKS;
    char pinfo[24];
    snprintf(pinfo, sizeof(pinfo), "T%u:%s", (unsigned)(st + 1u), mlf_preset_name(st, eng->project.tracks[st].preset));
    mlf_gfx_draw_text(g, 98u, 173u, pinfo, k_trk_col[st], C_PANEL, 1u);
    char sinfo[26];
    snprintf(sinfo, sizeof(sinfo), "%s", mlf_style_name(eng->project.style));
    mlf_gfx_draw_text(g, 98u, 186u, sinfo, C_GOLD, C_PANEL, 1u);
    char cinfo[26];
    snprintf(cinfo, sizeof(cinfo), "CHAOS:%u%% LEN:%u SW:%u",
             (unsigned)eng->project.chaos, (unsigned)eng->project.tracks[st].length, (unsigned)eng->project.swing);
    mlf_gfx_draw_text(g, 98u, 199u, cinfo, C_TAUPE, C_PANEL, 1u);

    draw_footer(g, ui, eng, "K1-4:VOL SEL:TRK ALG:M PRE:S");
}

static void render_chop_page(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng)
{
    draw_top_header(g, eng, "CHOP FX", "CHOP");
    mlf_gfx_draw_panel(g, 6u, 24u, 228u, 194u, C_PANEL, C_AMBER);
    mlf_gfx_fill_rect(g, 8u, 26u, 224u, 13u, C_HDR);
    mlf_gfx_draw_text(g, 14u, 29u, "CHOP EFFECTS MIX (27 KEYS=FX)", C_AMBER, C_HDR, 1u);

    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        uint8_t cm = eng->project.tracks[t].chop_mix;
        uint16_t sx = (uint16_t)(16u + t * 53u);
        bool on = (cm > 0u);
        char lbl[8];
        snprintf(lbl, sizeof(lbl), "%u:%s", (unsigned)(t + 1u), mlf_track_short(t));
        mlf_gfx_draw_text(g, (uint16_t)(sx + 6u), 44u, lbl, on ? k_trk_col[t] : C_TAUPE, C_PANEL, 1u);

        uint16_t bc = (cm == 100u) ? C_AMBER : (on ? C_MINT : C_DARK);
        mlf_gfx_fill_rect(g, (uint16_t)(sx + 5u), 55u, 36u, 11u, bc);
        mlf_gfx_draw_text(g, (uint16_t)(sx + 8u), 57u, (cm == 100u) ? "FULL" : (on ? "CHOP" : "DRY "),
                          on ? C_BG : C_TAUPE, bc, 1u);

        mlf_gfx_draw_panel(g, (uint16_t)(sx + 8u), 70u, 30u, 86u, C_DARK, C_LINE);
        uint16_t fh = (uint16_t)(((uint32_t)cm * 80u) / 100u);
        if (fh > 0u) {
            mlf_gfx_fill_rect(g, (uint16_t)(sx + 11u), (uint16_t)(70u + 83u - fh), 24u, fh, k_trk_col[t]);
        }
        char vbuf[8];
        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)cm);
        mlf_gfx_draw_text(g, (uint16_t)(sx + 8u), 160u, vbuf, on ? C_CREAM : C_TAUPE, C_PANEL, 1u);
        char kb[4];
        snprintf(kb, sizeof(kb), "K%u", (unsigned)(t + 1u));
        mlf_gfx_draw_text(g, (uint16_t)(sx + 16u), 171u, kb, C_AMBER, C_PANEL, 1u);
    }

    mlf_gfx_draw_panel(g, 14u, 184u, 212u, 28u, C_DARK, C_LINE);
    char cstat[36];
    if (ui->chop_white < 16u || ui->chop_black < 11u) {
        snprintf(cstat, sizeof(cstat), "W:%s B:%s",
                 mlf_chop_white_name(ui->chop_white), mlf_chop_black_name(ui->chop_black));
        mlf_gfx_draw_text(g, 20u, 189u, cstat, C_AMBER, C_DARK, 1u);
    } else {
        mlf_gfx_draw_text(g, 20u, 189u, "HOLD ANY KEY: LIVE CHOP!", C_MINT, C_DARK, 1u);
    }
    mlf_gfx_draw_text(g, 20u, 200u, "HOLD REC -> ALL TRACKS 100%", C_TAUPE, C_DARK, 1u);
    draw_footer(g, ui, eng, "K1-4:CHOP MIX  HOLD REC:100%");
}

static void render_main_page(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng)
{
    draw_top_header(g, eng, "MAIN CTL", "MAIN");
    mlf_gfx_draw_panel(g, 6u, 24u, 228u, 194u, C_PANEL, C_MINT);
    mlf_gfx_fill_rect(g, 8u, 26u, 224u, 13u, C_HDR);
    mlf_gfx_draw_text(g, 14u, 29u, "COZY GROOVE & CHAOS", C_MINT, C_HDR, 1u);

    const char *labels[4] = { "K1: TEMPO BPM", "K2: DILLA SWG", "K3: LOOP STEPS", "K4: CHAOS LEVEL" };
    char vals[4][18];
    uint16_t pcts[4];
    uint16_t cols[4] = { C_AMBER, C_GOLD, C_MINT, C_CORAL };

    snprintf(vals[0], sizeof(vals[0]), "%u BPM", (unsigned)eng->project.bpm);
    pcts[0] = (uint16_t)(((uint32_t)(eng->project.bpm - 60u) * 100u) / 80u);

    snprintf(vals[1], sizeof(vals[1]), "%u%%", (unsigned)eng->project.swing);
    pcts[1] = (uint16_t)(((uint32_t)(eng->project.swing - 50u) * 100u) / 25u);

    uint8_t len = eng->project.tracks[ui->selected_track].length;
    snprintf(vals[2], sizeof(vals[2]), "%u STEPS", (unsigned)len);
    pcts[2] = (uint16_t)(((uint32_t)len * 100u) / 64u);

    const char *mood = (eng->project.chaos <= 25u) ? "COZY" : ((eng->project.chaos <= 65u) ? "JAZZY" : "WILD!");
    snprintf(vals[3], sizeof(vals[3]), "%u%% %s", (unsigned)eng->project.chaos, mood);
    pcts[3] = eng->project.chaos;

    for (uint8_t i = 0u; i < 4u; ++i) {
        uint16_t ry = (uint16_t)(46u + i * 36u);
        mlf_gfx_draw_text(g, 16u, ry, labels[i], C_CREAM, C_PANEL, 1u);
        mlf_gfx_draw_text(g, 140u, ry, vals[i], cols[i], C_PANEL, 1u);
        mlf_gfx_draw_panel(g, 16u, (uint16_t)(ry + 11u), 208u, 15u, C_DARK, C_LINE);
        uint16_t fw = (uint16_t)(((uint32_t)(pcts[i] > 100u ? 100u : pcts[i]) * 202u) / 100u);
        if (fw > 0u) mlf_gfx_fill_rect(g, 19u, (uint16_t)(ry + 14u), fw, 9u, cols[i]);
    }

    char info[36];
    snprintf(info, sizeof(info), "%s  KEY:%s %s",
             mlf_style_name(eng->project.style),
             mlf_note_name_pc(eng->harmony.root_pc),
             mlf_scale_short(eng->harmony.scale));
    mlf_gfx_draw_text(g, 16u, 196u, info, C_AMBER, C_PANEL, 1u);
    draw_footer(g, ui, eng, "K1-4:EDIT  ALG:STYLE  HOME:MIX");
}

static void render_fx_page(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng)
{
    char tag[10];
    snprintf(tag, sizeof(tag), "FX %u/5", (unsigned)(ui->fx_subpage + 1u));
    draw_top_header(g, eng, "TAPE FX", tag);

    const mlf_fx_cfg_t *fx = &eng->project.fx;

    /* Page 5/5: FX Mini-Mixer (4 knobs = Mix of FLT / SAT / DLY / REV, 0% = auto-bypass OFF) */
    if (ui->fx_subpage == 4u) {
        mlf_gfx_draw_panel(g, 6u, 24u, 228u, 194u, C_PANEL, C_CORAL);
        mlf_gfx_fill_rect(g, 8u, 26u, 224u, 13u, C_HDR);
        mlf_gfx_draw_text(g, 14u, 29u, "FX MINI-MIXER (5/5, 0%=OFF)", C_CORAL, C_HDR, 1u);

        const char *flbl[4] = { "FLT", "SAT", "DLY", "REV" };
        uint8_t mixes[4] = { fx->flt_mix, fx->sat_mix, fx->dly_mix, fx->rev_mix };
        uint16_t fcol[4] = { C_MINT, C_AMBER, C_GOLD, C_LAV };

        for (uint8_t i = 0u; i < 4u; ++i) {
            uint16_t sx = (uint16_t)(16u + i * 53u);
            bool active = (mixes[i] > 0u);
            mlf_gfx_draw_text(g, (uint16_t)(sx + 10u), 46u, flbl[i], active ? fcol[i] : C_TAUPE, C_PANEL, 1u);
            uint16_t bc = active ? C_MINT : C_DARK;
            mlf_gfx_fill_rect(g, (uint16_t)(sx + 5u), 58u, 36u, 11u, bc);
            mlf_gfx_draw_text(g, (uint16_t)(sx + 14u), 60u, active ? "ON" : "OFF", active ? C_BG : C_TAUPE, bc, 1u);

            mlf_gfx_draw_panel(g, (uint16_t)(sx + 8u), 74u, 30u, 108u, C_DARK, C_LINE);
            uint16_t fh = (uint16_t)(((uint32_t)mixes[i] * 102u) / 100u);
            if (fh > 0u) {
                mlf_gfx_fill_rect(g, (uint16_t)(sx + 11u), (uint16_t)(74u + 105u - fh), 24u, fh, fcol[i]);
            }
            char vbuf[8];
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)mixes[i]);
            mlf_gfx_draw_text(g, (uint16_t)(sx + 8u), 188u, vbuf, active ? C_CREAM : C_TAUPE, C_PANEL, 1u);
            char kb[4];
            snprintf(kb, sizeof(kb), "K%u", (unsigned)(i + 1u));
            mlf_gfx_draw_text(g, (uint16_t)(sx + 16u), 202u, kb, C_AMBER, C_PANEL, 1u);
        }
        draw_footer(g, ui, eng, "SEL:PAGE 1-5  K1-4:MIX (0=OFF)");
        return;
    }

    mlf_gfx_draw_panel(g, 6u, 24u, 228u, 194u, C_PANEL, C_AMBER);
    mlf_gfx_fill_rect(g, 8u, 26u, 224u, 13u, C_HDR);
    char wtitle[28];
    snprintf(wtitle, sizeof(wtitle), "%s (%u/5)", k_fx_names[ui->fx_subpage], (unsigned)(ui->fx_subpage + 1u));
    mlf_gfx_draw_text(g, 14u, 29u, wtitle, C_AMBER, C_HDR, 1u);

    const char *pl[4] = { "P1", "P2", "P3", "MIX" };
    char pv[4][16];
    uint16_t pp[4] = { 0, 0, 0, 0 };
    uint16_t col = C_MINT;
    bool fx_on = false;

    if (ui->fx_subpage == 0u) {
        col = C_MINT; fx_on = (fx->flt_mix > 0u);
        pl[0] = "K1 CUTOFF"; pl[1] = "K2 RESON"; pl[2] = "K3 WARM"; pl[3] = "K4 MIX";
        snprintf(pv[0], sizeof(pv[0]), "%s %u", fx->flt_cutoff < 50u ? "LP" : (fx->flt_cutoff > 50u ? "HP" : "BYP"), (unsigned)fx->flt_cutoff);
        snprintf(pv[1], sizeof(pv[1]), "%u%%", (unsigned)fx->flt_res);
        snprintf(pv[2], sizeof(pv[2]), "%u%%", (unsigned)fx->flt_tone);
        snprintf(pv[3], sizeof(pv[3]), "%u%%", (unsigned)fx->flt_mix);
        pp[0] = fx->flt_cutoff; pp[1] = fx->flt_res; pp[2] = fx->flt_tone; pp[3] = fx->flt_mix;
    } else if (ui->fx_subpage == 1u) {
        col = C_AMBER; fx_on = (fx->sat_mix > 0u);
        pl[0] = "K1 DRIVE"; pl[1] = "K2 MODE"; pl[2] = "K3 COLOR"; pl[3] = "K4 MIX";
        snprintf(pv[0], sizeof(pv[0]), "%u%%", (unsigned)fx->sat_drive);
        snprintf(pv[1], sizeof(pv[1]), "%s", k_sat_modes[fx->sat_mode % 3u]);
        snprintf(pv[2], sizeof(pv[2]), "%u%%", (unsigned)fx->sat_color);
        snprintf(pv[3], sizeof(pv[3]), "%u%%", (unsigned)fx->sat_mix);
        pp[0] = fx->sat_drive; pp[1] = (uint16_t)((fx->sat_mode % 3u) * 50u); pp[2] = fx->sat_color; pp[3] = fx->sat_mix;
    } else if (ui->fx_subpage == 2u) {
        col = C_GOLD; fx_on = (fx->dly_mix > 0u);
        pl[0] = "K1 TIME"; pl[1] = "K2 FDBK"; pl[2] = "K3 TONE"; pl[3] = "K4 MIX";
        snprintf(pv[0], sizeof(pv[0]), "%s", k_dly_divs[fx->dly_div % 5u]);
        snprintf(pv[1], sizeof(pv[1]), "%u%%", (unsigned)fx->dly_fb);
        snprintf(pv[2], sizeof(pv[2]), "%u%%", (unsigned)fx->dly_tone);
        snprintf(pv[3], sizeof(pv[3]), "%u%%", (unsigned)fx->dly_mix);
        pp[0] = (uint16_t)((fx->dly_div % 5u) * 25u); pp[1] = fx->dly_fb; pp[2] = fx->dly_tone; pp[3] = fx->dly_mix;
    } else {
        col = C_LAV; fx_on = (fx->rev_mix > 0u);
        pl[0] = "K1 DECAY"; pl[1] = "K2 DAMP"; pl[2] = "K3 SIZE"; pl[3] = "K4 MIX";
        snprintf(pv[0], sizeof(pv[0]), "%u%%", (unsigned)fx->rev_decay);
        snprintf(pv[1], sizeof(pv[1]), "%u%%", (unsigned)fx->rev_damp);
        snprintf(pv[2], sizeof(pv[2]), "%u%%", (unsigned)fx->rev_size);
        snprintf(pv[3], sizeof(pv[3]), "%u%%", (unsigned)fx->rev_mix);
        pp[0] = fx->rev_decay; pp[1] = fx->rev_damp; pp[2] = fx->rev_size; pp[3] = fx->rev_mix;
    }

    for (uint8_t i = 0u; i < 4u; ++i) {
        uint16_t ry = (uint16_t)(46u + i * 36u);
        mlf_gfx_draw_text(g, 16u, ry, pl[i], C_CREAM, C_PANEL, 1u);
        mlf_gfx_draw_text(g, 152u, ry, pv[i], (i == 3u && !fx_on) ? C_TAUPE : col, C_PANEL, 1u);
        mlf_gfx_draw_panel(g, 16u, (uint16_t)(ry + 11u), 208u, 15u, C_DARK, C_LINE);
        uint16_t fw = (uint16_t)(((uint32_t)(pp[i] > 100u ? 100u : pp[i]) * 202u) / 100u);
        if (fw > 0u) mlf_gfx_fill_rect(g, 19u, (uint16_t)(ry + 14u), fw, 9u, (i == 3u && !fx_on) ? C_TAUPE : col);
    }

    mlf_gfx_draw_text(g, 16u, 196u, fx_on ? "STATUS: ACTIVE" : "STATUS: BYPASS (MIX 0%)",
                      fx_on ? C_MINT : C_TAUPE, C_PANEL, 1u);
    draw_footer(g, ui, eng, "TURN SELECT: FX 1-5  HOME:MIX");
}

static void draw_step_cell(mlf_gfx_t *g, const mlf_engine_t *eng, uint8_t trk,
                           uint8_t page, uint8_t slot, uint8_t play_step, uint8_t sel_step)
{
    uint8_t stp = (uint8_t)(page * 16u + slot);
    uint8_t len = eng->project.tracks[trk].length;
    uint16_t col = (uint16_t)(slot & 7u);
    uint16_t row = (uint16_t)(slot >> 3);
    uint16_t x = (uint16_t)(8u + col * 28u);
    uint16_t y = (uint16_t)(58u + row * 34u);

    const mlf_scene_t *sc = &eng->project.scenes[eng->project.active_scene % MLF_NUM_SCENES];
    bool active = false;
    bool slide  = false;
    if (trk == MLF_TRK_DRUMS) {
        active = (sc->drums[stp].mask != 0u);
        slide = (sc->drums[stp].mask & MLF_DRUM_BIT_SNARE) != 0u;
    } else {
        const mlf_mel_step_t *ms = (trk == MLF_TRK_BASS) ? &sc->bass[stp]
                                 : ((trk == MLF_TRK_CHORD) ? &sc->chord[stp] : &sc->lead[stp]);
        active = ((ms->flags & 1u) != 0u) && (ms->note > 0u);
        slide = (ms->flags & 2u) != 0u;
    }

    bool in_loop = (stp < len);
    bool is_play = (stp == play_step);
    bool is_sel  = (stp == sel_step);
    uint16_t bg = in_loop ? (active ? k_trk_col[trk] : C_DARK) : C_BG;
    uint16_t brd = is_play ? C_CREAM : (is_sel ? C_GOLD : C_LINE);
    mlf_gfx_draw_panel(g, x, y, 25u, 30u, bg, brd);
    if (slide && active) mlf_gfx_fill_rect(g, (uint16_t)(x + 4u), (uint16_t)(y + 22u), 17u, 3u, C_BG);
    if (is_play) mlf_gfx_fill_rect(g, (uint16_t)(x + 5u), (uint16_t)(y + 4u), 15u, 3u, C_CREAM);
}

static void render_track_page(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng)
{
    uint8_t trk = ui->selected_track % MLF_NUM_TRACKS;
    const mlf_track_cfg_t *tc = &eng->project.tracks[trk];
    char tag[10];
    snprintf(tag, sizeof(tag), "P%u/%u", (unsigned)(ui->step_page + 1u), (unsigned)((tc->length + 15u) / 16u));
    draw_top_header(g, eng, "TRACK", tag);

    /* Top 4-Track selector strip */
    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        uint16_t px = (uint16_t)(8u + t * 57u);
        bool sel = (t == trk);
        uint16_t bg = sel ? k_trk_col[t] : (eng->project.tracks[t].mute ? C_DARK : C_PANEL);
        mlf_gfx_draw_panel(g, px, 23u, 53u, 15u, bg, sel ? C_CREAM : C_LINE);
        mlf_gfx_draw_text(g, (uint16_t)(px + 6u), 27u, mlf_track_name(t), sel ? C_BG : C_CREAM, bg, 1u);
    }

    char hdr[36];
    snprintf(hdr, sizeof(hdr), "%s  LEN:%u", mlf_preset_name(trk, tc->preset), (unsigned)tc->length);
    mlf_gfx_draw_text(g, 8u, 44u, hdr, k_trk_col[trk], C_BG, 1u);

    uint8_t ps = current_play_step(eng, trk);
    for (uint8_t s = 0u; s < 16u; ++s) {
        draw_step_cell(g, eng, trk, ui->step_page, s, ps, ui->selected_step);
    }

    /* Bottom: 4 Track Timbre Macros (K1..K4) + Compact Cozy Rainy Window Cat */
    mlf_gfx_draw_panel(g, 8u, 130u, 224u, 88u, C_PANEL, C_LINE);
    for (uint8_t k = 0u; k < 4u; ++k) {
        uint16_t ry = (uint16_t)(136u + k * 20u);
        char ml[10];
        snprintf(ml, sizeof(ml), "K%u %s", (unsigned)(k + 1u), mlf_param_label(trk, k));
        mlf_gfx_draw_text(g, 13u, (uint16_t)(ry + 2u), ml, C_CREAM, C_PANEL, 1u);
        mlf_gfx_draw_panel(g, 64u, ry, 62u, 13u, C_DARK, C_LINE);
        uint16_t fw = (uint16_t)(((uint32_t)tc->p[k] * 56u) / 100u);
        if (fw > 0u) mlf_gfx_fill_rect(g, 67u, (uint16_t)(ry + 3u), fw, 7u, k_trk_col[trk]);
        char vb[6];
        snprintf(vb, sizeof(vb), "%3u", (unsigned)tc->p[k]);
        mlf_gfx_draw_text(g, 129u, (uint16_t)(ry + 2u), vb, C_AMBER, C_PANEL, 1u);
    }

    draw_rainy_cat_box(g, 154u, 140u, 74u, 68u, ui->anim_frame,
                       eng->mixer.peak[MLF_TRK_DRUMS], eng->mixer.peak[MLF_TRK_CHORD],
                       eng->project.auto_mode != 0u, ui->chop_key_mask != 0u, eng->seq.playing);

    draw_footer(g, ui, eng, "2-5:VARY 8-11:MUTE/SND PRE:SND");
}

static void render_about_page(mlf_gfx_t *g, const mlf_engine_t *eng)
{
    draw_top_header(g, eng, "ABOUT", "V2.0");
    mlf_gfx_draw_text(g, 28u, 26u, "MOONLOFI V" MLF_VERSION_STRING, C_AMBER, C_BG, 2u);
    mlf_gfx_draw_text(g, 42u, 45u, MLF_ABOUT_AUTHOR, C_MINT, C_BG, 1u);
    mlf_gfx_draw_qr(g, 58u, 58u, 4u, MLF_ABOUT_PROJECT_URL);
    mlf_gfx_draw_text(g, 16u, 198u, "AUDIOTECH.PROJETOPRIMATA.COM", C_CREAM, C_BG, 1u);
}

static void render_screensaver(mlf_gfx_t *g, const mlf_ui_t *ui, const mlf_engine_t *eng)
{
    mlf_gfx_fill_rect(g, 0u, 0u, MLF_UI_W, MLF_UI_H, C_BG);

    /* Gentle rainy midnight streaks */
    for (int r = 0; r < 14; ++r) {
        int rx = (r * 37 + (int)ui->anim_frame * 2) % 232;
        int ry = (r * 29 + (int)ui->anim_frame * 4) % 130;
        mlf_gfx_draw_line(g, rx, ry, rx - 3, ry + 8, (r & 1) ? C_LINE : C_HDR);
    }

    /* Iconic Spinning MOONLOFI C-60 Cassette + Peeking Headphones Cat! */
    draw_cassette_icon(g, 34, 28, 172, 92, ui->anim_frame, eng->seq.playing);
    draw_lofi_cat_head(g, 184, 24, ui->anim_frame,
                       (eng->mixer.peak[MLF_TRK_DRUMS] > 0.20f) ? 1 : 0,
                       eng->project.auto_mode != 0u || eng->mixer.peak[MLF_TRK_CHORD] > 0.14f,
                       ui->chop_key_mask != 0u);
    mlf_gfx_draw_text(g, 56u, 36u, "MOONLOFI C-60", C_BG, C_CORAL, 1u);

    char hud[36];
    snprintf(hud, sizeof(hud), "%u BPM  %s %s  %s",
             (unsigned)eng->project.bpm,
             mlf_note_name_pc(eng->harmony.root_pc),
             mlf_scale_short(eng->harmony.scale),
             eng->project.auto_mode ? mlf_automix_phase_short(eng->seq.automix.phase) : "COZY");
    mlf_gfx_draw_text(g, 34u, 127u, hud, C_MINT, C_BG, 1u);

    /* Real-time warm amber audio oscilloscope */
    mlf_gfx_draw_panel(g, 12u, 144u, 216u, 72u, C_PANEL, C_AMBER);
    int prev_x = 16, prev_y = 180;
    for (uint16_t i = 0u; i < 64u; ++i) {
        float s = eng->mixer.scope[(eng->mixer.scope_w + i) & 63u];
        int ny = 180 - (int)(mlf_clampf(s, -1.0f, 1.0f) * 30.0f);
        int nx = 18 + (int)(i * 3u);
        if (i > 0u) mlf_gfx_draw_line(g, prev_x, prev_y, nx, ny, C_AMBER);
        prev_x = nx; prev_y = ny;
    }
    mlf_gfx_draw_text(g, 42u, 224u, "PRESS ANY KEY TO WAKE", C_TAUPE, C_BG, 1u);
}

void mlf_ui_render(mlf_ui_t *ui, const mlf_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;
    mlf_gfx_t *g = &ui->gfx;

    if (ui->page == MLF_PAGE_SCREENSAVER) {
        if (ui->needs_full_redraw || ui->anim_dirty) {
            render_screensaver(g, ui, eng);
            ui->needs_full_redraw = false;
            ui->anim_dirty = false;
        }
        return;
    }

    if (!ui->needs_full_redraw) {
        if (ui->hold_overlay_visible && ui->anim_dirty) {
            draw_hold_ring_modal(g, ui);
            ui->anim_dirty = false;
            return;
        }
        if (eng->seq.playing != ui->last_playing || (eng->project.auto_mode != 0u) != ui->last_auto_mode) {
            ui->last_playing = eng->seq.playing;
            ui->last_auto_mode = (eng->project.auto_mode != 0u);
            ui->needs_full_redraw = true;
        }
        if (!ui->needs_full_redraw) {
            if (ui->page == MLF_PAGE_SPLASH && ui->anim_dirty) {
                mlf_gfx_fill_rect(g, 56u, 24u, 128u, 88u, C_BG);
                mlf_gfx_fill_circle(g, 120, 74, 42, C_HDR);
                mlf_gfx_draw_circle(g, 120, 74, 42, C_AMBER);
                draw_cassette_icon(g, 62, 48, 116, 58, ui->anim_frame, true);
                draw_lofi_cat_head(g, 120, 44, ui->anim_frame, ((ui->anim_frame >> 3) & 1u), true, false);
                ui->anim_dirty = false;
            } else if (ui->page == MLF_PAGE_MIXER && ui->anim_dirty) {
                for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
                    uint8_t px = (uint8_t)(mlf_clampf(eng->mixer.peak[t], 0.0f, 1.0f) * 74.0f);
                    if (px != ui->last_vu_px[t]) {
                        draw_mixer_vu_bar(g, t, px);
                        ui->last_vu_px[t] = px;
                    }
                }
                draw_rainy_cat_box(g, 11u, 171u, 82u, 44u, ui->anim_frame,
                                   eng->mixer.peak[MLF_TRK_DRUMS], eng->mixer.peak[MLF_TRK_CHORD],
                                   eng->project.auto_mode != 0u, ui->chop_key_mask != 0u, eng->seq.playing);
                ui->anim_dirty = false;
            } else if (ui->page == MLF_PAGE_TRACK) {
                uint8_t trk = ui->selected_track % MLF_NUM_TRACKS;
                uint8_t ps = current_play_step(eng, trk);
                if (ps != ui->last_play_step) {
                    uint8_t base = (uint8_t)(ui->step_page * 16u);
                    if (ui->last_play_step >= base && ui->last_play_step < base + 16u) {
                        draw_step_cell(g, eng, trk, ui->step_page, (uint8_t)(ui->last_play_step - base), ps, ui->selected_step);
                    }
                    if (ps >= base && ps < base + 16u) {
                        draw_step_cell(g, eng, trk, ui->step_page, (uint8_t)(ps - base), ps, ui->selected_step);
                    }
                    ui->last_play_step = ps;
                }
                if (ui->anim_dirty) {
                    draw_rainy_cat_box(g, 154u, 140u, 74u, 68u, ui->anim_frame,
                                       eng->mixer.peak[MLF_TRK_DRUMS], eng->mixer.peak[MLF_TRK_CHORD],
                                       eng->project.auto_mode != 0u, ui->chop_key_mask != 0u, eng->seq.playing);
                    ui->anim_dirty = false;
                }
            }
            return;
        }
    }

    /* Full screen redraw */
    mlf_gfx_fill_rect(g, 0u, 0u, MLF_UI_W, MLF_UI_H, C_BG);

    if (ui->page == MLF_PAGE_SPLASH) {
        for (int r = 0; r < 18; ++r) {
            int rx = (r * 37 + 11) % 230;
            int ry = (r * 53 + 17) % 210;
            mlf_gfx_draw_line(g, rx, ry, rx - 4, ry + 12, C_LINE);
        }
        mlf_gfx_fill_circle(g, 120, 74, 42, C_HDR);
        mlf_gfx_draw_circle(g, 120, 74, 42, C_AMBER);
        draw_cassette_icon(g, 62, 48, 116, 58, ui->anim_frame, true);
        draw_lofi_cat_head(g, 120, 44, ui->anim_frame, 0, true, false);

        mlf_gfx_draw_panel(g, 20u, 118u, 200u, 36u, C_PANEL, C_AMBER);
        mlf_gfx_draw_text(g, 48u, 126u, "MOONLOFI", C_AMBER, C_PANEL, 3u);

        mlf_gfx_draw_text(g, 36u, 162u, MLF_ABOUT_TAGLINE, C_MINT, C_BG, 1u);
        mlf_gfx_fill_rect(g, 34u, 182u, 172u, 18u, C_CORAL);
        mlf_gfx_draw_text(g, 44u, 188u, "PRESS ANY KEY TO JAM", C_BG, C_CORAL, 1u);
        mlf_gfx_draw_text(g, 42u, 218u, MLF_ABOUT_AUTHOR, C_TAUPE, C_BG, 1u);
    } else if (ui->page == MLF_PAGE_MIXER) {
        render_mixer_page(g, ui, eng);
    } else if (ui->page == MLF_PAGE_MAIN) {
        render_main_page(g, ui, eng);
    } else if (ui->page == MLF_PAGE_FX) {
        render_fx_page(g, ui, eng);
    } else if (ui->page == MLF_PAGE_CHOP) {
        render_chop_page(g, ui, eng);
    } else if (ui->page == MLF_PAGE_ABOUT) {
        render_about_page(g, eng);
    } else {
        render_track_page(g, ui, eng);
    }

    draw_hold_ring_modal(g, ui);
    ui->last_playing = eng->seq.playing;
    ui->last_auto_mode = (eng->project.auto_mode != 0u);
    ui->needs_full_redraw = false;
    ui->anim_dirty = false;
}

/* ==================== 41 PHYSICAL HARDWARE LEDs ==================== */

uint8_t mlf_ui_btn_led(const mlf_ui_t *ui, const mlf_engine_t *eng, uint16_t btn_id)
{
    if (!ui || !eng || btn_id >= MLF_BTN_COUNT) return 0u;
    switch (btn_id) {
    case MLF_BTN_OCT_PLUS:
        if (!eng->seq.playing) return 1u;
        return ((eng->seq.total_steps & 3u) == 0u) ? 3u : 2u;
    case MLF_BTN_FX:   return (ui->page == MLF_PAGE_FX) ? 3u : 1u;
    case MLF_BTN_HOME: return (ui->page == MLF_PAGE_MIXER || ui->page == MLF_PAGE_MAIN) ? 3u : 1u;
    case MLF_BTN_GLO:  return eng->project.auto_mode ? 3u : 1u;
    case MLF_BTN_REC:  return (ui->page == MLF_PAGE_CHOP || ui->chop_key_mask != 0u) ? 3u : 1u;
    case MLF_BTN_SEL:  case MLF_BTN_ENV: case MLF_BTN_LFO: case MLF_BTN_EDIT:
        return ((uint8_t)(btn_id - MLF_BTN_SEL) == ui->selected_track) ? 3u : 1u;
    case MLF_BTN_SAVE: case MLF_BTN_ARP: case MLF_BTN_SEQ: case MLF_BTN_PLAY: {
        uint8_t t = (uint8_t)(btn_id - MLF_BTN_SAVE);
        if (eng->project.tracks[t].mute) return 0u;
        return (t == ui->selected_track) ? 2u : 1u;
    }
    default: return 1u;
    }
}

uint8_t mlf_ui_key_led(const mlf_ui_t *ui, const mlf_engine_t *eng, uint16_t key_id)
{
    if (!ui || !eng || key_id >= 27u) return 0u;
    if (ui->chop_key_mask & (1u << key_id)) return 3u;
    bool is_blk = (mlf_key_to_black_idx(key_id) >= 0);
    if (ui->page == MLF_PAGE_CHOP) return is_blk ? 2u : 1u;
    return is_blk ? 1u : 0u;
}
