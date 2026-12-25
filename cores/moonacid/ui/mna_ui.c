/* MOONACID v2.0 — 240x240 RGB565 Cyberpunk / Deep-Space Neon UI
 * Features: Animated Acid Blob Mascot, Circular Hold Ring confirmation, Live 4-Track Mixer,
 * MAIN (BPM/SWING/STEPS 4..64/CHAOS), 5-Page Global FX (w/ Auto-Bypass FX Mixer),
 * 27-Key Live CHOP Performance Remix + CHOP_FX Mixer, & Deep-Space Oscilloscope Screensaver! */
#include "mna/ui.h"
#include "about_links.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ==================== CYBERPUNK / DEEP-SPACE NEON RGB565 PALETTE ==================== */
#define C_BG      0x0822u /* Deep space violet-black (#070514) */
#define C_SCAN    0x1043u /* Subtle CRT scanline / grid */
#define C_PANEL   0x1084u /* Dark HUD cockpit panel */
#define C_PANEL2  0x18C7u /* Highlighted selected cockpit panel */
#define C_HDR     0x1886u /* Top cyber header bar */
#define C_DARK    0x0801u /* Deep recessed meter well */
#define C_ACID    0x3FF0u /* Neon Acid Green (#38FF80) */
#define C_PINK    0xF951u /* Hot Cyber Pink (#FF2888) */
#define C_CYAN    0x279Fu /* Laser Cyan (#20F0FF) */
#define C_GOLD    0xFE68u /* Plasma Gold */
#define C_PURPLE  0xB21Fu /* Electric Purple */
#define C_TXT     0xF7BEu /* Crisp starlight white */
#define C_MUTED   0x6330u /* Muted space slate */

static const uint16_t k_trk_col[MNA_NUM_TRACKS] = {
    C_CYAN,   /* 1:DRUMS */
    C_ACID,   /* 2:ACID A */
    C_PINK,   /* 3:ACID B */
    C_GOLD    /* 4:RAVE HI */
};

static const char *k_fx_names[5] = {
    "DJ FILTER", "ACID DRIVE", "SYNC DELAY", "SPACE REV", "FX MIXER"
};
static const char *k_sat_modes[3] = { "TAPE", "12-B", "DIOD" };
static const char *k_dly_divs[5]  = { "1/16", "1/8 ", "3/16", "1/4 ", "1/8D" };

static const uint16_t k_stars[12][3] = {
    {16, 38, C_CYAN}, {52, 48, C_TXT}, {98, 32, C_PURPLE},
    {165, 42, C_CYAN}, {214, 50, C_TXT}, {222, 88, C_PINK},
    {18, 166, C_TXT}, {198, 175, C_CYAN}, {74, 186, C_PURPLE},
    {140, 172, C_TXT}, {215, 152, C_GOLD}, {32, 204, C_CYAN}
};

/* ==================== CYBERPUNK HUD HELPERS ==================== */

static void draw_brackets(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t len, uint16_t col)
{
    mna_gfx_fill_rect(g, x, y, len, 2u, col);
    mna_gfx_fill_rect(g, x, y, 2u, len, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - len), y, len, 2u, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - 2u), y, 2u, len, col);
    mna_gfx_fill_rect(g, x, (uint16_t)(y + h - 2u), len, 2u, col);
    mna_gfx_fill_rect(g, x, (uint16_t)(y + h - len), 2u, len, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - len), (uint16_t)(y + h - 2u), len, 2u, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - 2u), (uint16_t)(y + h - len), 2u, len, col);
}

static void draw_space_bg(mna_gfx_t *g)
{
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, MNA_UI_H, C_BG);
    for (uint16_t y = 24u; y < MNA_UI_H; y += 3u) {
        mna_gfx_fill_rect(g, 0u, y, MNA_UI_W, 1u, C_SCAN);
    }
    for (int i = 0; i < 12; ++i) {
        mna_gfx_fill_rect(g, k_stars[i][0], k_stars[i][1], 1u, 1u, k_stars[i][2]);
    }
}

static void draw_orbital_moon_bg(mna_gfx_t *g)
{
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, MNA_UI_H, C_BG);
    static const uint16_t splash_stars[16][3] = {
        {14, 18, C_CYAN}, {38, 42, C_TXT}, {64, 22, C_PURPLE}, {92, 16, C_TXT},
        {148, 20, C_CYAN}, {182, 34, C_TXT}, {218, 24, C_PINK}, {226, 66, C_CYAN},
        {22, 88, C_PURPLE}, {44, 128, C_TXT}, {204, 108, C_TXT}, {224, 146, C_PURPLE},
        {16, 178, C_CYAN}, {58, 198, C_TXT}, {168, 194, C_CYAN}, {212, 214, C_TXT}
    };
    for (int i = 0; i < 16; ++i) {
        mna_gfx_fill_rect(g, splash_stars[i][0], splash_stars[i][1], 1u, 1u, splash_stars[i][2]);
    }

    const int cx = 120, cy = 96, rad = 38;
    for (int dy = -rad; dy <= rad; ++dy) {
        for (int dx = -rad; dx <= rad; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= rad * rad) {
                int shade = dx + dy;
                uint16_t col = (shade < -16) ? 0x24AAu : ((shade < 10) ? 0x1A68u : ((shade < 26) ? 0x208Au : 0x1044u));
                int c1 = (dx + 14) * (dx + 14) + (dy + 10) * (dy + 10);
                int c2 = (dx - 12) * (dx - 12) + (dy - 14) * (dy - 14);
                if (c1 < 34 || c2 < 24) col = (shade < 0) ? 0x1866u : 0x0822u;
                mna_gfx_fill_rect(g, (uint16_t)(cx + dx), (uint16_t)(cy + dy), 1u, 1u, col);
            }
        }
    }
    for (int a = -70; a <= 70; ++a) {
        float t = (float)a / 70.0f;
        int rx = cx + a;
        int ry_f = cy + (int)(13.0f * sqrtf(1.0f - t * t * 0.85f)) + (a / 5);
        int ry_b = cy - (int)(13.0f * sqrtf(1.0f - t * t * 0.85f)) + (a / 5);
        int dx_b = rx - cx, dy_b = ry_b - cy;
        if (dx_b * dx_b + dy_b * dy_b > rad * rad && ry_b >= 0 && ry_b < (int)MNA_UI_H) {
            mna_gfx_fill_rect(g, (uint16_t)rx, (uint16_t)ry_b, 1u, 2u, C_PURPLE);
        }
        if (rx >= 0 && rx < (int)MNA_UI_W && ry_f >= 0 && ry_f < (int)MNA_UI_H) {
            mna_gfx_fill_rect(g, (uint16_t)rx, (uint16_t)ry_f, 1u, 2u, (a & 3) ? C_CYAN : C_PINK);
        }
    }
}

/* ==================== ANIMATED ACID BLOB MASCOT ==================== */
/* Bounces on Kick, widens eyes with Cutoff, melts/leans on Slide, bubbles on Accent/CHOP! */
static void draw_acid_blob(mna_gfx_t *g, uint16_t cx, uint16_t cy, uint16_t frame,
                           float kick_pk, float acid_pk, uint8_t cut_pct, uint8_t res_pct,
                           bool accented, bool slided, bool chopping, bool playing)
{
    int bounce = 0;
    int squash = 0;
    if (kick_pk > 0.28f) {
        squash = 2;
        bounce = 1;
    } else if (playing) {
        static const int8_t bob[4] = { 0, -1, -2, -1 };
        bounce = bob[(frame >> 1) & 3u];
    } else {
        bounce = ((frame >> 3) & 1u) ? -1 : 0;
    }
    int lean = slided ? 2 : (chopping ? (((frame & 1u) ? 2 : -2)) : 0);

    int bx = (int)cx - 13 - squash;
    int by = (int)cy - 9 + bounce + (squash > 0 ? 1 : 0);
    int bw = 26 + squash * 2;
    int bh = 20 - squash;

    /* Glowing neon antenna on top */
    static const int8_t ant_sway[4] = { -2, 0, 2, 0 };
    int ax = (int)cx + lean + ant_sway[(frame >> 2) & 3u];
    int ay = by - 7;
    uint16_t tip_col = (chopping) ? C_GOLD : ((accented || res_pct > 65u || acid_pk > 0.38f) ? C_PINK : C_CYAN);
    mna_gfx_fill_rect(g, (uint16_t)((int)cx + lean), (uint16_t)(by - 4), 2u, 5u, C_CYAN);
    mna_gfx_fill_rect(g, (uint16_t)(ax - 2), (uint16_t)ay, 5u, 4u, tip_col);
    mna_gfx_fill_rect(g, (uint16_t)(ax - 1), (uint16_t)(ay + 1), 2u, 2u, C_TXT);

    /* Slime blob silhouette + melting drip when slided */
    uint16_t body_col = chopping ? C_GOLD : ((accented && playing) ? 0x5FF4u : C_ACID);
    uint16_t shade_col = chopping ? 0xA440u : 0x1B88u;
    mna_gfx_fill_rect(g, (uint16_t)((int)cx - 10), (uint16_t)((int)cy + 13), 20u, 2u, C_SCAN);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 4 + lean), (uint16_t)by, (uint16_t)(bw - 8), 4u, body_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 2 + lean), (uint16_t)(by + 3), (uint16_t)(bw - 4), (uint16_t)(bh - 6), body_col);
    mna_gfx_fill_rect(g, (uint16_t)bx, (uint16_t)(by + 7), (uint16_t)bw, (uint16_t)(bh - 9), body_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 2), (uint16_t)(by + bh - 3), (uint16_t)(bw - 4), 2u, shade_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 3), (uint16_t)(by + bh - 1), 6u, slided ? 4u : 2u, body_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + bw - 9), (uint16_t)(by + bh - 1), 6u, 2u, body_col);
    /* Glossy forehead highlight */
    mna_gfx_fill_rect(g, (uint16_t)(bx + 5 + lean), (uint16_t)(by + 3), 4u, 2u, C_TXT);

    /* Expressive eyes: blink periodically & widen with Cutoff! */
    bool blink = ((frame & 63u) == 0u || (frame & 63u) == 1u);
    int ex1 = (int)cx - 6 + lean;
    int ex2 = (int)cx + 2 + lean;
    int ey = by + 6;
    if (blink) {
        mna_gfx_fill_rect(g, (uint16_t)ex1, (uint16_t)(ey + 2), 4u, 2u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)ex2, (uint16_t)(ey + 2), 4u, 2u, C_BG);
    } else if (cut_pct < 32u) {
        mna_gfx_fill_rect(g, (uint16_t)ex1, (uint16_t)(ey + 1), 4u, 3u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)ex2, (uint16_t)(ey + 1), 4u, 3u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)(ex1 + 1), (uint16_t)(ey + 2), 2u, 1u, C_CYAN);
        mna_gfx_fill_rect(g, (uint16_t)(ex2 + 1), (uint16_t)(ey + 2), 2u, 1u, C_CYAN);
    } else {
        uint16_t eh = (cut_pct > 68u || chopping) ? 6u : 5u;
        mna_gfx_fill_rect(g, (uint16_t)ex1, (uint16_t)ey, 5u, eh, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)ex2, (uint16_t)ey, 5u, eh, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)(ex1 + 1), (uint16_t)(ey + 1), 2u, 2u, C_TXT);
        mna_gfx_fill_rect(g, (uint16_t)(ex2 + 1), (uint16_t)(ey + 1), 2u, 2u, C_TXT);
        if (cut_pct > 68u || chopping) {
            mna_gfx_fill_rect(g, (uint16_t)(ex1 + 3), (uint16_t)(ey + 4), 1u, 1u, C_PINK);
            mna_gfx_fill_rect(g, (uint16_t)(ex2 + 3), (uint16_t)(ey + 4), 1u, 1u, C_PINK);
        }
    }

    /* Cyber pink cheeks */
    mna_gfx_fill_rect(g, (uint16_t)(ex1 - 3), (uint16_t)(ey + 5), 2u, 2u, C_PINK);
    mna_gfx_fill_rect(g, (uint16_t)(ex2 + 5), (uint16_t)(ey + 5), 2u, 2u, C_PINK);

    /* Reactive mouth: squelch "O" on accent / high reso / chop, happy smile when grooving */
    int my = by + 13;
    if (accented || chopping || res_pct > 68u || acid_pk > 0.35f) {
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 3 + lean), (uint16_t)my, 6u, 4u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 2 + lean), (uint16_t)(my + 2), 4u, 2u, C_PINK);
    } else if (playing) {
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 4 + lean), (uint16_t)my, 8u, 2u, C_BG);
    } else {
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 3 + lean), (uint16_t)(my + 1), 6u, 1u, C_BG);
    }

    /* Floating neon acid bubbles on Accent / CHOP / high Reso */
    if (playing || chopping || res_pct > 55u) {
        int b1y = (int)cy - 11 - (int)((frame * 2u) % 10u);
        int b2y = (int)cy - 8  - (int)(((frame * 2u) + 5u) % 10u);
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 19), (uint16_t)b1y, 2u, 2u, C_CYAN);
        mna_gfx_fill_rect(g, (uint16_t)((int)cx + 17), (uint16_t)b2y, 2u, 2u,
                          (chopping || accented || res_pct > 62u) ? C_PINK : C_ACID);
    }
}

static void draw_blob_pod(mna_gfx_t *g, uint16_t x, uint16_t y, const mna_ui_t *ui, const mna_engine_t *eng)
{
    mna_gfx_fill_rect(g, x, y, 48u, 36u, C_DARK);
    mna_gfx_draw_rect(g, x, y, 48u, 36u, (ui->chop_key_mask != 0u) ? C_GOLD : (eng->seq.last_acid_accent ? C_PINK : C_CYAN));
    draw_acid_blob(g, (uint16_t)(x + 24u), (uint16_t)(y + 19u), ui->anim_frame,
                   eng->mixer.peak[MNA_TRK_DRUMS], eng->mixer.peak[MNA_TRK_ACID_A],
                   eng->project.tracks[MNA_TRK_ACID_A].p[0], eng->project.tracks[MNA_TRK_ACID_A].p[1],
                   eng->seq.last_acid_accent, eng->seq.last_acid_slide,
                   (ui->chop_key_mask != 0u), eng->seq.playing);
}

static void set_toast(mna_ui_t *ui, const char *msg)
{
    if (!ui || !msg) return;
    snprintf(ui->toast, sizeof(ui->toast), "%s", msg);
    ui->toast_ms = 1400u;
    ui->needs_full_redraw = true;
}

static bool wake_if_splash_or_saver(mna_ui_t *ui)
{
    ui->idle_ms = 0u;
    if (ui->page == MNA_PAGE_SPLASH) {
        ui->page = MNA_PAGE_MIXER;
        ui->needs_full_redraw = true;
        return true;
    }
    if (ui->page == MNA_PAGE_SCREENSAVER) {
        ui->page = (ui->prev_page < MNA_PAGE_SCREENSAVER) ? ui->prev_page : MNA_PAGE_MIXER;
        ui->needs_full_redraw = true;
        return true;
    }
    return false;
}

static uint8_t current_play_step(const mna_engine_t *eng, uint8_t trk)
{
    if (!eng->seq.playing) return 255u;
    uint8_t len = eng->project.tracks[trk].length;
    if (len < 4u || len > MNA_MAX_STEPS) len = 16u;
    return (uint8_t)((eng->seq.step_idx[trk] + len - 1u) % len);
}

void mna_ui_init(mna_ui_t *ui, uint16_t *fb)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    mna_gfx_init(&ui->gfx, fb);
    ui->page           = MNA_PAGE_SPLASH;
    ui->prev_page      = MNA_PAGE_MIXER;
    ui->selected_track = MNA_TRK_ACID_A;
    ui->needs_full_redraw = true;
    ui->last_play_step = 255u;
    ui->chop_white     = 255u;
    ui->chop_black     = 255u;
}

void mna_ui_set_page(mna_ui_t *ui, mna_ui_page_t page)
{
    if (!ui || page >= MNA_PAGE_COUNT) return;
    ui->idle_ms = 0u;
    if (ui->page != page) {
        ui->page = page;
        ui->needs_full_redraw = true;
    }
}

/* ==================== HOLD ACTION EXECUTION (CIRCULAR RING) ==================== */

static void execute_hold_action(mna_ui_t *ui, mna_engine_t *eng, mna_hold_action_t act)
{
    switch (act) {
    case MNA_HOLD_CHOP_ALL_100:
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            eng->project.tracks[t].chop_mix = 100u;
        }
        eng->dirty_gen++;
        ui->page = MNA_PAGE_CHOP;
        set_toast(ui, "ALL CHOP MIX: 100%!");
        break;
    case MNA_HOLD_NEW_FULL_TRACK:
        mna_gen_full_track(&eng->project, &eng->rng);
        mna_analyze_harmony(&eng->project, &eng->harmony);
        mna_engine_sync_params(eng);
        eng->dirty_gen++;
        set_toast(ui, "NEW ACID TRACK!");
        break;
    case MNA_HOLD_NEW_PRESET_T1:
    case MNA_HOLD_NEW_PRESET_T2:
    case MNA_HOLD_NEW_PRESET_T3:
    case MNA_HOLD_NEW_PRESET_T4: {
        uint8_t t = (uint8_t)(act - MNA_HOLD_NEW_PRESET_T1);
        ui->selected_track = t;
        mna_gen_new_track_preset(&eng->project, t, &eng->rng);
        eng->dirty_gen++;
        char buf[28];
        snprintf(buf, sizeof(buf), "T%u:%s", (unsigned)(t + 1u),
                 mna_preset_name(t, eng->project.tracks[t].preset));
        set_toast(ui, buf);
        break;
    }
    case MNA_HOLD_OPEN_MAIN:
        ui->page = MNA_PAGE_MAIN;
        ui->needs_full_redraw = true;
        break;
    case MNA_HOLD_SAVE_FLASH:
        ui->manual_save_req = true;
        set_toast(ui, "SAVING FLASH...");
        break;
    default:
        break;
    }
}

void mna_ui_service(mna_ui_t *ui, mna_engine_t *eng, uint32_t dt_ms)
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

    /* 20s idle oscilloscope screensaver */
    if (ui->page != MNA_PAGE_SPLASH && ui->page != MNA_PAGE_SCREENSAVER && ui->active_hold == MNA_HOLD_NONE) {
        ui->idle_ms += dt_ms;
        if (ui->idle_ms >= MNA_SCREENSAVER_TIMEOUT_MS) {
            ui->prev_page = ui->page;
            ui->page = MNA_PAGE_SCREENSAVER;
            ui->needs_full_redraw = true;
        }
    }

    /* Button hold progress -> Circular Hold Ring modal */
    mna_hold_action_t cur_act = MNA_HOLD_NONE;
    uint16_t cur_ms = 0u;
    uint16_t threshold_ms = 850u;

    for (uint16_t b = 0u; b < MNA_BTN_COUNT; ++b) {
        if (!ui->btn_down[b] || ui->btn_hold_fired[b]) continue;
        ui->btn_hold_ms[b] = (uint16_t)((ui->btn_hold_ms[b] + dt_ms > 5000u) ? 5000u : (ui->btn_hold_ms[b] + dt_ms));

        mna_hold_action_t act = MNA_HOLD_NONE;
        uint16_t thr = 850u;
        switch (b) {
        case MNA_BTN_REC:       act = MNA_HOLD_CHOP_ALL_100;   thr = 800u; break;
        case MNA_BTN_GLO:       act = MNA_HOLD_NEW_FULL_TRACK; thr = 900u; break;
        case MNA_BTN_HOME:      act = MNA_HOLD_OPEN_MAIN;      thr = 450u; break;
        case MNA_BTN_SAVE:      act = MNA_HOLD_NEW_PRESET_T1;  thr = 750u; break;
        case MNA_BTN_ARP:       act = MNA_HOLD_NEW_PRESET_T2;  thr = 750u; break;
        case MNA_BTN_SEQ:       act = MNA_HOLD_NEW_PRESET_T3;  thr = 750u; break;
        case MNA_BTN_PLAY:      act = MNA_HOLD_NEW_PRESET_T4;  thr = 750u; break;
        case MNA_BTN_OCT_MINUS: act = MNA_HOLD_SAVE_FLASH;     thr = 700u; break;
        default: break;
        }

        if (act != MNA_HOLD_NONE && ui->btn_hold_ms[b] >= 180u) {
            cur_act = act;
            cur_ms = ui->btn_hold_ms[b];
            threshold_ms = thr;
            if (cur_ms >= thr) {
                ui->btn_hold_fired[b] = true;
                ui->active_hold = MNA_HOLD_NONE;
                ui->hold_pct = 0u;
                ui->hold_overlay_visible = false;
                execute_hold_action(ui, eng, act);
                ui->needs_full_redraw = true;
                return;
            }
        }
    }

    if (cur_act != MNA_HOLD_NONE) {
        uint8_t pct = (uint8_t)(((uint32_t)(cur_ms - 180u) * 100u) / (uint32_t)(threshold_ms - 180u));
        if (pct > 100u) pct = 100u;
        ui->active_hold = cur_act;
        ui->hold_pct = pct;
        ui->hold_overlay_visible = true;
        ui->anim_dirty = true;
    } else if (ui->hold_overlay_visible) {
        ui->active_hold = MNA_HOLD_NONE;
        ui->hold_pct = 0u;
        ui->hold_overlay_visible = false;
        ui->needs_full_redraw = true;
    }
}

/* ==================== UNIFIED PANEL BUTTON HANDLER (0..13) ==================== */

void mna_ui_on_button(mna_ui_t *ui, mna_engine_t *eng, uint16_t btn_id, bool pressed)
{
    if (!ui || !eng || btn_id >= MNA_BTN_COUNT) return;
    if (pressed && wake_if_splash_or_saver(ui)) {
        if (btn_id != MNA_BTN_OCT_PLUS) return;
    }
    ui->idle_ms = 0u;

    if (pressed) {
        ui->btn_down[btn_id] = true;
        ui->btn_hold_ms[btn_id] = 0u;
        ui->btn_hold_fired[btn_id] = false;

        switch (btn_id) {
        case MNA_BTN_OCT_PLUS: /* OCT+: PLAY / STOP */
            (void)mna_engine_post_play_toggle(eng);
            ui->needs_full_redraw = true;
            break;

        case MNA_BTN_FX: /* 1 FX: 5-page Global FX */
            if (ui->page == MNA_PAGE_FX) {
                ui->fx_subpage = (uint8_t)((ui->fx_subpage + 1u) % 5u);
            } else {
                ui->page = MNA_PAGE_FX;
            }
            ui->needs_full_redraw = true;
            break;

        case MNA_BTN_SEL:  /* 2 SEL: Harmony-locked Pattern variation Track 1 (DRUMS) */
        case MNA_BTN_ENV:  /* 3 ENV: Harmony-locked Pattern variation Track 2 (ACID A) */
        case MNA_BTN_LFO:  /* 4 LFO: Harmony-locked Pattern variation Track 3 (ACID B) */
        case MNA_BTN_EDIT: { /* 5 EDIT: Harmony-locked Pattern variation Track 4 (RAVE HI) */
            uint8_t t = (uint8_t)(btn_id - MNA_BTN_SEL);
            ui->selected_track = t;
            mna_gen_vary_track_pattern(&eng->project, t, &eng->rng);
            mna_analyze_harmony(&eng->project, &eng->harmony);
            eng->dirty_gen++;
            char buf[28];
            snprintf(buf, sizeof(buf), "VARY %s (%s %s)",
                     mna_track_short(t),
                     mna_note_name_pc(eng->harmony.root_pc),
                     mna_scale_short(eng->harmony.scale));
            set_toast(ui, buf);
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
    case MNA_BTN_HOME: /* 7 HOME tap -> Live 4-Track Mixer (or toggle TRACK) */
        ui->page = (ui->page == MNA_PAGE_MIXER) ? MNA_PAGE_TRACK : MNA_PAGE_MIXER;
        ui->needs_full_redraw = true;
        break;

    case MNA_BTN_GLO: { /* 6 GLO tap -> Acid DJ Auto-Mix ON/OFF (starts from current beat!) */
        bool next = (eng->project.auto_mode == 0u);
        mna_automix_set_active(&eng->seq.automix, &eng->project, next);
        set_toast(ui, next ? "AUTO-MIX ON (TAP GLO:OFF)" : "AUTO-MIX: OFF");
        break;
    }

    case MNA_BTN_REC: /* 12 REC tap -> CHOP_FX 4-Track Chop Mixer */
        ui->page = (ui->page == MNA_PAGE_CHOP) ? MNA_PAGE_MIXER : MNA_PAGE_CHOP;
        ui->needs_full_redraw = true;
        break;

    case MNA_BTN_SAVE: /* 8 SAVE tap -> Toggle Mute Track 1 */
    case MNA_BTN_ARP:  /* 9 ARP tap  -> Toggle Mute Track 2 */
    case MNA_BTN_SEQ:  /* 10 SEQ tap -> Toggle Mute Track 3 */
    case MNA_BTN_PLAY: { /* 11 PLAY tap -> Toggle Mute Track 4 */
        uint8_t t = (uint8_t)(btn_id - MNA_BTN_SAVE);
        eng->project.tracks[t].mute ^= 1u;
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        char buf[28];
        snprintf(buf, sizeof(buf), "%s %s",
                 eng->project.tracks[t].mute ? "MUTE" : "UNMUTE",
                 mna_track_short(t));
        set_toast(ui, buf);
        break;
    }

    case MNA_BTN_OCT_MINUS: { /* OCT- tap -> MIXER<->TRACK or cycle step page */
        if (ui->page != MNA_PAGE_TRACK) {
            ui->page = MNA_PAGE_TRACK;
        } else {
            uint8_t len = eng->project.tracks[ui->selected_track].length;
            uint8_t pages = (uint8_t)((len + 15u) / 16u);
            if (pages <= 1u) {
                ui->page = MNA_PAGE_MIXER;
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

/* ==================== 27-KEY LIVE CHOP PERFORMANCE REMIX HANDLER ==================== */

void mna_ui_on_key(mna_ui_t *ui, mna_engine_t *eng, uint16_t key_id, bool pressed)
{
    if (!ui || !eng || key_id >= 27u) return;
    if (pressed && wake_if_splash_or_saver(ui)) return;
    ui->idle_ms = 0u;

    if (pressed) ui->chop_key_mask |= (1u << key_id);
    else         ui->chop_key_mask &= ~(1u << key_id);

    int8_t wi = mna_key_to_white_idx(key_id);
    int8_t bi = mna_key_to_black_idx(key_id);

    if (pressed) {
        if (wi >= 0) ui->chop_white = (uint8_t)wi;
        if (bi >= 0) ui->chop_black = (uint8_t)bi;
    } else {
        if (wi >= 0 && ui->chop_white == (uint8_t)wi) {
            ui->chop_white = 255u;
            for (uint16_t k = 0u; k < 27u; ++k) {
                if ((ui->chop_key_mask & (1u << k)) && mna_key_to_white_idx(k) >= 0) {
                    ui->chop_white = (uint8_t)mna_key_to_white_idx(k);
                }
            }
        }
        if (bi >= 0 && ui->chop_black == (uint8_t)bi) {
            ui->chop_black = 255u;
            for (uint16_t k = 0u; k < 27u; ++k) {
                if ((ui->chop_key_mask & (1u << k)) && mna_key_to_black_idx(k) >= 0) {
                    ui->chop_black = (uint8_t)mna_key_to_black_idx(k);
                }
            }
        }
    }

    (void)mna_engine_post_chop_keys(eng, ui->chop_key_mask, ui->chop_white, ui->chop_black);
    ui->needs_full_redraw = true;
}

/* ==================== 7 ENCODERS HANDLER (K1..K4, ALG, PRESETS, SELECT) ==================== */

static uint8_t clamp_u8(int v, int lo, int hi)
{
    if (v < lo) return (uint8_t)lo;
    if (v > hi) return (uint8_t)hi;
    return (uint8_t)v;
}

void mna_ui_on_encoder(mna_ui_t *ui, mna_engine_t *eng, uint16_t enc_id, int16_t delta)
{
    if (!ui || !eng || delta == 0) return;
    if (wake_if_splash_or_saver(ui)) return;
    ui->idle_ms = 0u;

    uint8_t trk = ui->selected_track % MNA_NUM_TRACKS;
    int dir = (delta > 0) ? 1 : -1;
    int step4 = delta * 4;

    if (enc_id == MNA_ENC_SELECT) {
        if (ui->page == MNA_PAGE_FX) {
            ui->fx_subpage = (uint8_t)(((int)ui->fx_subpage + dir + 5) % 5);
        } else {
            ui->selected_track = (uint8_t)(((int)ui->selected_track + dir + (int)MNA_NUM_TRACKS) % (int)MNA_NUM_TRACKS);
        }
        ui->needs_full_redraw = true;
        return;
    }

    if (enc_id == MNA_ENC_PRESETS) {
        if (ui->page == MNA_PAGE_MIXER) {
            eng->project.tracks[trk].solo = (delta > 0) ? 1u : 0u;
        } else {
            mna_track_cfg_t *tc = &eng->project.tracks[trk];
            tc->preset = (uint8_t)(((int)tc->preset + dir + (int)MNA_NUM_PRESETS) % (int)MNA_NUM_PRESETS);
            mna_preset_defaults(trk, tc->preset, tc->p);
        }
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (enc_id == MNA_ENC_ALGORITHM) {
        if (ui->page == MNA_PAGE_MIXER) {
            eng->project.tracks[trk].mute = (delta > 0) ? 1u : 0u;
        } else {
            eng->project.style = (uint8_t)(((int)eng->project.style + dir + (int)MNA_STYLE_COUNT) % (int)MNA_STYLE_COUNT);
        }
        ui->needs_full_redraw = true;
        return;
    }

    if (enc_id >= 4u) return;

    if (ui->page == MNA_PAGE_CHOP) {
        /* CHOP_FX Mixer: K1..K4 = CHOP MIX 0..100% per track */
        eng->project.tracks[enc_id].chop_mix = clamp_u8((int)eng->project.tracks[enc_id].chop_mix + step4, 0, 100);
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MNA_PAGE_MIXER) {
        /* Live 4-Track Mixer: K1..K4 = direct Volume per track */
        eng->project.tracks[enc_id].volume = clamp_u8((int)eng->project.tracks[enc_id].volume + step4, 0, 100);
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MNA_PAGE_MAIN) {
        /* MAIN: K1=BPM, K2=SWING, K3=STEPS (4/8/12/16/24/32/64), K4=CHAOS */
        if (enc_id == MNA_ENC_K1) {
            eng->project.bpm = clamp_u8((int)eng->project.bpm + delta * 2, 80, 175);
            mna_engine_sync_params(eng);
        } else if (enc_id == MNA_ENC_K2) {
            eng->project.swing = clamp_u8((int)eng->project.swing + delta, 50, 75);
            mna_engine_sync_params(eng);
        } else if (enc_id == MNA_ENC_K3) {
            int idx = 3;
            uint8_t cur = eng->project.tracks[trk].length;
            for (int i = 0; i < (int)MNA_NUM_STEP_LENGTHS; ++i) {
                if (k_mna_step_lengths[i] == cur) { idx = i; break; }
            }
            idx += dir;
            if (idx < 0) idx = 0;
            if (idx >= (int)MNA_NUM_STEP_LENGTHS) idx = (int)MNA_NUM_STEP_LENGTHS - 1;
            uint8_t nl = k_mna_step_lengths[idx];
            for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) eng->project.tracks[t].length = nl;
            ui->step_page = 0u;
        } else {
            eng->project.chaos = clamp_u8((int)eng->project.chaos + step4, 0, 100);
        }
        eng->dirty_gen++;
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MNA_PAGE_FX) {
        mna_fx_cfg_t *fx = &eng->project.fx;
        switch (ui->fx_subpage) {
        case 0u:
            if (enc_id == 0u) fx->flt_cutoff = clamp_u8((int)fx->flt_cutoff + step4, 0, 100);
            else if (enc_id == 1u) fx->flt_res = clamp_u8((int)fx->flt_res + step4, 0, 100);
            else if (enc_id == 2u) fx->flt_tone = clamp_u8((int)fx->flt_tone + step4, 0, 100);
            else fx->flt_mix = clamp_u8((int)fx->flt_mix + step4, 0, 100);
            break;
        case 1u:
            if (enc_id == 0u) fx->sat_drive = clamp_u8((int)fx->sat_drive + step4, 0, 100);
            else if (enc_id == 1u) fx->sat_mode = (uint8_t)(((int)fx->sat_mode + dir + 3) % 3);
            else if (enc_id == 2u) fx->sat_color = clamp_u8((int)fx->sat_color + step4, 0, 100);
            else fx->sat_mix = clamp_u8((int)fx->sat_mix + step4, 0, 100);
            break;
        case 2u:
            if (enc_id == 0u) fx->dly_div = (uint8_t)(((int)fx->dly_div + dir + 5) % 5);
            else if (enc_id == 1u) fx->dly_fb = clamp_u8((int)fx->dly_fb + step4, 0, 88);
            else if (enc_id == 2u) fx->dly_tone = clamp_u8((int)fx->dly_tone + step4, 0, 100);
            else fx->dly_mix = clamp_u8((int)fx->dly_mix + step4, 0, 100);
            break;
        case 3u:
            if (enc_id == 0u) fx->rev_decay = clamp_u8((int)fx->rev_decay + step4, 0, 100);
            else if (enc_id == 1u) fx->rev_damp = clamp_u8((int)fx->rev_damp + step4, 0, 100);
            else if (enc_id == 2u) fx->rev_size = clamp_u8((int)fx->rev_size + step4, 0, 100);
            else fx->rev_mix = clamp_u8((int)fx->rev_mix + step4, 0, 100);
            break;
        default: /* FX 5/5 Mini-Mixer */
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

/* ==================== PAGE RENDERERS (CYBER-SPACE NEON HUD) ==================== */

static void draw_top_bar(mna_gfx_t *g, const mna_engine_t *eng, const char *title, const char *right_tag)
{
    uint16_t hbg = eng->project.auto_mode ? 0x5824u : C_HDR;
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, 20u, hbg);
    mna_gfx_fill_rect(g, 0u, 20u, MNA_UI_W, 2u, eng->project.auto_mode ? C_PINK : C_CYAN);

    mna_gfx_draw_text(g, 5u, 6u, title, C_ACID, hbg, 1u);

    char mid[20];
    snprintf(mid, sizeof(mid), "%u %s %s",
             (unsigned)eng->project.bpm,
             mna_note_name_pc(eng->harmony.root_pc),
             mna_scale_short(eng->harmony.scale));
    mna_gfx_draw_text(g, 82u, 6u, mid, C_GOLD, hbg, 1u);

    if (right_tag) {
        mna_gfx_draw_text(g, 174u, 6u, right_tag, C_CYAN, hbg, 1u);
    } else {
        uint16_t bc = eng->project.auto_mode ? C_GOLD : (eng->seq.playing ? C_ACID : C_PINK);
        const char *st = eng->project.auto_mode ? mna_automix_phase_short(eng->seq.automix.phase)
                       : (eng->seq.playing ? "PLAY" : "STOP");
        mna_gfx_fill_rect(g, 198u, 4u, 36u, 12u, bc);
        mna_gfx_draw_text(g, 204u, 6u, st, C_BG, bc, 1u);
    }
}

static void draw_footer(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng, const char *hint)
{
    mna_gfx_fill_rect(g, 0u, 222u, MNA_UI_W, 18u, C_HDR);
    mna_gfx_fill_rect(g, 0u, 221u, MNA_UI_W, 1u, C_CYAN);
    if (ui->chop_white < 16u || ui->chop_black < 11u) {
        char cbuf[36];
        if (ui->chop_white < 16u && ui->chop_black < 11u) {
            snprintf(cbuf, sizeof(cbuf), "CHOP:%s+%s",
                     mna_chop_white_name(ui->chop_white), mna_chop_black_name(ui->chop_black));
        } else if (ui->chop_white < 16u) {
            snprintf(cbuf, sizeof(cbuf), "CHOP LIVE: %s", mna_chop_white_name(ui->chop_white));
        } else {
            snprintf(cbuf, sizeof(cbuf), "CHOP FX: %s", mna_chop_black_name(ui->chop_black));
        }
        mna_gfx_fill_rect(g, 2u, 224u, 236u, 14u, C_GOLD);
        mna_gfx_draw_text(g, 8u, 227u, cbuf, C_BG, C_GOLD, 1u);
    } else if (ui->toast_ms > 0u && ui->toast[0]) {
        mna_gfx_fill_rect(g, 2u, 224u, 236u, 14u, C_PINK);
        mna_gfx_draw_text(g, 8u, 227u, ui->toast, C_TXT, C_PINK, 1u);
    } else if (eng && eng->project.auto_mode) {
        char abuf[38];
        snprintf(abuf, sizeof(abuf), "AUTO-MIX [%02u/16 %s] GLO:EXIT",
                 (unsigned)((eng->seq.automix.bar_count & 15u) + 1u),
                 mna_automix_phase_short(eng->seq.automix.phase));
        mna_gfx_fill_rect(g, 2u, 224u, 236u, 14u, C_GOLD);
        mna_gfx_draw_text(g, 6u, 227u, abuf, C_BG, C_GOLD, 1u);
    } else {
        mna_gfx_draw_text(g, 6u, 227u, hint, C_CYAN, C_HDR, 1u);
    }
}

static void draw_hold_ring_modal(mna_gfx_t *g, const mna_ui_t *ui)
{
    if (!ui->hold_overlay_visible || ui->active_hold == MNA_HOLD_NONE) return;
    const char *title = "CONFIRM";
    const char *sub   = "HOLD...";
    uint16_t ring_c   = C_ACID;
    switch (ui->active_hold) {
    case MNA_HOLD_CHOP_ALL_100:   title = "CHOP 100%";  sub = "ALL CHOP 100%"; ring_c = C_GOLD; break;
    case MNA_HOLD_NEW_FULL_TRACK: title = "ACID GEN";   sub = "NEW 4-TRK!";    ring_c = C_PINK; break;
    case MNA_HOLD_NEW_PRESET_T1:  title = "PRESET T1";  sub = "NEW DRUM KIT";  ring_c = C_CYAN; break;
    case MNA_HOLD_NEW_PRESET_T2:  title = "PRESET T2";  sub = "NEW ACID A";    ring_c = C_ACID; break;
    case MNA_HOLD_NEW_PRESET_T3:  title = "PRESET T3";  sub = "NEW ACID B";    ring_c = C_PINK; break;
    case MNA_HOLD_NEW_PRESET_T4:  title = "PRESET T4";  sub = "NEW RAVE HI";   ring_c = C_GOLD; break;
    case MNA_HOLD_OPEN_MAIN:      title = "MAIN CTL";   sub = "OPEN MAIN";     ring_c = C_ACID; break;
    case MNA_HOLD_SAVE_FLASH:     title = "FLASH A/B";  sub = "SAVE PROJECT";  ring_c = C_CYAN; break;
    default: break;
    }
    mna_gfx_fill_rect(g, 50u, 62u, 140u, 118u, C_BG);
    mna_gfx_draw_rect(g, 50u, 62u, 140u, 118u, ring_c);
    draw_brackets(g, 50u, 62u, 140u, 118u, 10u, C_CYAN);
    mna_gfx_fill_rect(g, 52u, 64u, 136u, 14u, C_HDR);
    mna_gfx_draw_text(g, 82u, 67u, title, ring_c, C_HDR, 1u);

    mna_gfx_draw_circle_ring(g, 120, 120, 26, 4, ui->hold_pct, ring_c, C_PANEL);
    char pbuf[8];
    snprintf(pbuf, sizeof(pbuf), "%u%%", (unsigned)ui->hold_pct);
    mna_gfx_draw_text(g, 108u, 117u, pbuf, C_TXT, C_BG, 1u);
    mna_gfx_draw_text(g, 74u, 162u, sub, C_GOLD, C_BG, 1u);
}

static void draw_mixer_vu_bar(mna_gfx_t *g, uint8_t trk, uint8_t vu_px)
{
    uint16_t sx = (uint16_t)(8u + trk * 57u);
    uint16_t vx = (uint16_t)(sx + 38u);
    uint16_t vy = 52u;
    uint16_t vh = 78u;
    if (vu_px > vh) vu_px = (uint8_t)vh;
    mna_gfx_fill_rect(g, vx, vy, 9u, vh, C_DARK);
    if (vu_px > 0u) {
        uint16_t fill_y = (uint16_t)(vy + vh - vu_px);
        uint16_t col = (vu_px > 62u) ? C_PINK : ((vu_px > 42u) ? C_GOLD : C_ACID);
        mna_gfx_fill_rect(g, (uint16_t)(vx + 1u), fill_y, 7u, vu_px, col);
    }
}

static void render_mixer_page(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    draw_top_bar(g, eng, "MOONACID", NULL);

    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        const mna_track_cfg_t *tc = &eng->project.tracks[t];
        bool sel = (t == ui->selected_track);
        uint16_t sx = (uint16_t)(8u + t * 57u);
        uint16_t sy = 26u, sw = 53u, sh = 146u;

        mna_gfx_fill_rect(g, sx, sy, sw, sh, sel ? C_PANEL2 : C_PANEL);
        mna_gfx_draw_rect(g, sx, sy, sw, sh, sel ? k_trk_col[t] : C_MUTED);

        mna_gfx_fill_rect(g, (uint16_t)(sx + 2u), (uint16_t)(sy + 2u), (uint16_t)(sw - 4u), 13u,
                          sel ? k_trk_col[t] : C_HDR);
        char lbl[8];
        snprintf(lbl, sizeof(lbl), "%u:%s", (unsigned)(t + 1u), mna_track_short(t));
        mna_gfx_draw_text(g, (uint16_t)(sx + 6u), (uint16_t)(sy + 5u), lbl,
                          sel ? C_BG : k_trk_col[t], sel ? k_trk_col[t] : C_HDR, 1u);

        uint16_t fy = 52u, fh = 78u;
        mna_gfx_fill_rect(g, (uint16_t)(sx + 7u), fy, 26u, fh, C_DARK);
        mna_gfx_draw_rect(g, (uint16_t)(sx + 7u), fy, 26u, fh, C_MUTED);
        uint16_t fill_h = (uint16_t)(((uint32_t)tc->volume * (fh - 4u)) / 100u);
        if (fill_h > 0u) {
            uint16_t fc = tc->mute ? C_MUTED : k_trk_col[t];
            mna_gfx_fill_rect(g, (uint16_t)(sx + 9u), (uint16_t)(fy + fh - 2u - fill_h), 22u, fill_h, fc);
        }
        uint16_t cap_y = (uint16_t)(fy + fh - 6u - (((uint32_t)tc->volume * (fh - 10u)) / 100u));
        mna_gfx_fill_rect(g, (uint16_t)(sx + 5u), cap_y, 30u, 5u, C_TXT);

        uint8_t vu_px = (uint8_t)(mna_clampf(eng->mixer.peak[t], 0.0f, 1.0f) * 76.0f);
        draw_mixer_vu_bar(g, t, vu_px);

        char vbuf[8];
        snprintf(vbuf, sizeof(vbuf), "%3u", (unsigned)tc->volume);
        mna_gfx_draw_text(g, (uint16_t)(sx + 6u), 134u, vbuf, C_TXT, sel ? C_PANEL2 : C_PANEL, 1u);

        uint16_t mc = tc->mute ? C_PINK : C_DARK;
        uint16_t sc = tc->solo ? C_GOLD : C_DARK;
        mna_gfx_fill_rect(g, (uint16_t)(sx + 5u), 148u, 18u, 11u, mc);
        mna_gfx_draw_text(g, (uint16_t)(sx + 11u), 150u, "M", tc->mute ? C_TXT : C_MUTED, mc, 1u);
        mna_gfx_fill_rect(g, (uint16_t)(sx + 26u), 148u, 18u, 11u, sc);
        mna_gfx_draw_text(g, (uint16_t)(sx + 32u), 150u, "S", tc->solo ? C_BG : C_MUTED, sc, 1u);
    }

    /* Bottom Cockpit: Animated Acid Blob Pod + Active Track Preset & Style */
    mna_gfx_fill_rect(g, 8u, 176u, 224u, 42u, C_PANEL);
    mna_gfx_draw_rect(g, 8u, 176u, 224u, 42u, C_CYAN);
    draw_blob_pod(g, 11u, 179u, ui, eng);

    uint8_t st = ui->selected_track % MNA_NUM_TRACKS;
    char pinfo[26];
    snprintf(pinfo, sizeof(pinfo), "T%u:%s", (unsigned)(st + 1u), mna_preset_name(st, eng->project.tracks[st].preset));
    mna_gfx_draw_text(g, 65u, 182u, pinfo, k_trk_col[st], C_PANEL, 1u);
    char sinfo[28];
    snprintf(sinfo, sizeof(sinfo), "%s CHAOS:%u%%", mna_style_name(eng->project.style), (unsigned)eng->project.chaos);
    mna_gfx_draw_text(g, 65u, 195u, sinfo, C_GOLD, C_PANEL, 1u);
    mna_gfx_draw_text(g, 65u, 207u, "HLD HOME:MAIN  GLO:AUTO", C_MUTED, C_PANEL, 1u);

    draw_footer(g, ui, eng, "K1-4:VOL SEL:TRK ALG:M PRE:S");
}

static void render_chop_page(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    draw_top_bar(g, eng, "CHOP_FX", "CHOP");
    mna_gfx_fill_rect(g, 6u, 26u, 228u, 192u, C_PANEL);
    mna_gfx_draw_rect(g, 6u, 26u, 228u, 192u, C_PINK);
    mna_gfx_draw_text(g, 16u, 32u, "CHOP EFFECTS MIX (27 KEYS)", C_GOLD, C_PANEL, 1u);

    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        uint8_t cm = eng->project.tracks[t].chop_mix;
        uint16_t sx = (uint16_t)(16u + t * 53u);
        bool on = (cm > 0u);
        char lbl[8];
        snprintf(lbl, sizeof(lbl), "%u:%s", (unsigned)(t + 1u), mna_track_short(t));
        mna_gfx_draw_text(g, (uint16_t)(sx + 6u), 46u, lbl, on ? k_trk_col[t] : C_MUTED, C_PANEL, 1u);

        uint16_t bc = (cm == 100u) ? C_GOLD : (on ? C_ACID : C_DARK);
        mna_gfx_fill_rect(g, (uint16_t)(sx + 5u), 57u, 36u, 11u, bc);
        mna_gfx_draw_text(g, (uint16_t)(sx + 8u), 59u, (cm == 100u) ? "FULL" : (on ? "CHOP" : "DRY "),
                          on ? C_BG : C_MUTED, bc, 1u);

        mna_gfx_fill_rect(g, (uint16_t)(sx + 8u), 72u, 30u, 82u, C_DARK);
        mna_gfx_draw_rect(g, (uint16_t)(sx + 8u), 72u, 30u, 82u, C_MUTED);
        uint16_t fh = (uint16_t)(((uint32_t)cm * 76u) / 100u);
        if (fh > 0u) {
            mna_gfx_fill_rect(g, (uint16_t)(sx + 11u), (uint16_t)(72u + 79u - fh), 24u, fh, k_trk_col[t]);
        }
        char vbuf[8];
        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)cm);
        mna_gfx_draw_text(g, (uint16_t)(sx + 8u), 158u, vbuf, on ? C_TXT : C_MUTED, C_PANEL, 1u);
        char kb[4];
        snprintf(kb, sizeof(kb), "K%u", (unsigned)(t + 1u));
        mna_gfx_draw_text(g, (uint16_t)(sx + 16u), 169u, kb, C_GOLD, C_PANEL, 1u);
    }

    mna_gfx_fill_rect(g, 14u, 182u, 212u, 28u, C_DARK);
    mna_gfx_draw_rect(g, 14u, 182u, 212u, 28u, (ui->chop_key_mask != 0u) ? C_GOLD : C_CYAN);
    if (ui->chop_white < 16u || ui->chop_black < 11u) {
        char cstat[36];
        snprintf(cstat, sizeof(cstat), "W:%s B:%s",
                 mna_chop_white_name(ui->chop_white), mna_chop_black_name(ui->chop_black));
        mna_gfx_draw_text(g, 20u, 187u, cstat, C_GOLD, C_DARK, 1u);
    } else {
        mna_gfx_draw_text(g, 20u, 187u, "HOLD ANY KEY: LIVE CHOP!", C_CYAN, C_DARK, 1u);
    }
    mna_gfx_draw_text(g, 20u, 198u, "HOLD 12 REC -> ALL 100%!", C_MUTED, C_DARK, 1u);
    draw_footer(g, ui, eng, "K1-4:CHOP MIX  HLD REC:100%");
}

static void render_main_page(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    draw_top_bar(g, eng, "MAIN CTL", "MAIN");
    mna_gfx_fill_rect(g, 6u, 26u, 228u, 192u, C_PANEL);
    mna_gfx_draw_rect(g, 6u, 26u, 228u, 192u, C_CYAN);
    mna_gfx_draw_text(g, 16u, 32u, "ACID MASTER GROOVE & CHAOS", C_ACID, C_PANEL, 1u);

    const char *labels[4] = { "K1: TEMPO BPM", "K2: SWING", "K3: LOOP STEPS", "K4: CHAOS LEVEL" };
    char vals[4][18];
    uint16_t pcts[4];
    uint16_t cols[4] = { C_CYAN, C_GOLD, C_ACID, C_PINK };

    snprintf(vals[0], sizeof(vals[0]), "%u BPM", (unsigned)eng->project.bpm);
    pcts[0] = (uint16_t)(((uint32_t)(eng->project.bpm > 80u ? eng->project.bpm - 80u : 0u) * 100u) / 95u);

    snprintf(vals[1], sizeof(vals[1]), "%u%%", (unsigned)eng->project.swing);
    pcts[1] = (uint16_t)(((uint32_t)(eng->project.swing > 50u ? eng->project.swing - 50u : 0u) * 100u) / 25u);

    uint8_t len = eng->project.tracks[ui->selected_track].length;
    snprintf(vals[2], sizeof(vals[2]), "%u STEPS", (unsigned)len);
    pcts[2] = (uint16_t)(((uint32_t)len * 100u) / 64u);

    const char *mood = (eng->project.chaos <= 25u) ? "TIGHT" : ((eng->project.chaos <= 65u) ? "ACID" : "RAVE!");
    snprintf(vals[3], sizeof(vals[3]), "%u%% %s", (unsigned)eng->project.chaos, mood);
    pcts[3] = eng->project.chaos;

    for (uint8_t i = 0u; i < 4u; ++i) {
        uint16_t ry = (uint16_t)(48u + i * 36u);
        mna_gfx_draw_text(g, 16u, ry, labels[i], C_TXT, C_PANEL, 1u);
        mna_gfx_draw_text(g, 140u, ry, vals[i], cols[i], C_PANEL, 1u);
        mna_gfx_fill_rect(g, 16u, (uint16_t)(ry + 11u), 208u, 15u, C_DARK);
        mna_gfx_draw_rect(g, 16u, (uint16_t)(ry + 11u), 208u, 15u, C_MUTED);
        uint16_t fw = (uint16_t)(((uint32_t)(pcts[i] > 100u ? 100u : pcts[i]) * 202u) / 100u);
        if (fw > 0u) mna_gfx_fill_rect(g, 19u, (uint16_t)(ry + 14u), fw, 9u, cols[i]);
    }

    char info[36];
    snprintf(info, sizeof(info), "STYLE:%s %s %s",
             mna_style_name(eng->project.style),
             mna_note_name_pc(eng->harmony.root_pc),
             mna_scale_short(eng->harmony.scale));
    mna_gfx_draw_text(g, 14u, 197u, info, C_GOLD, C_PANEL, 1u);
    draw_footer(g, ui, eng, "K1-4:EDIT  ALG:STYLE  HOME:MIX");
}

static void render_fx_page(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    char tag[10];
    snprintf(tag, sizeof(tag), "FX %u/5", (unsigned)(ui->fx_subpage + 1u));
    draw_top_bar(g, eng, "GLOBAL FX", tag);

    const mna_fx_cfg_t *fx = &eng->project.fx;

    /* Page 5/5: 4-Knob FX Mini-Mixer (0% = Real Auto-Bypass OFF!) */
    if (ui->fx_subpage == 4u) {
        mna_gfx_fill_rect(g, 6u, 26u, 228u, 192u, C_PANEL);
        mna_gfx_draw_rect(g, 6u, 26u, 228u, 192u, C_PINK);
        mna_gfx_draw_text(g, 16u, 32u, "FX MINI-MIXER (5/5) 0%=OFF", C_GOLD, C_PANEL, 1u);

        const char *flbl[4] = { "FLT", "SAT", "DLY", "REV" };
        uint8_t mixes[4] = { fx->flt_mix, fx->sat_mix, fx->dly_mix, fx->rev_mix };
        uint16_t fcol[4] = { C_CYAN, C_PINK, C_GOLD, C_PURPLE };

        for (uint8_t i = 0u; i < 4u; ++i) {
            uint16_t sx = (uint16_t)(16u + i * 53u);
            bool active = (mixes[i] > 0u);
            mna_gfx_draw_text(g, (uint16_t)(sx + 10u), 48u, flbl[i], active ? fcol[i] : C_MUTED, C_PANEL, 1u);
            uint16_t bc = active ? C_ACID : C_DARK;
            mna_gfx_fill_rect(g, (uint16_t)(sx + 5u), 60u, 36u, 11u, bc);
            mna_gfx_draw_text(g, (uint16_t)(sx + 14u), 62u, active ? "ON" : "OFF", active ? C_BG : C_MUTED, bc, 1u);

            mna_gfx_fill_rect(g, (uint16_t)(sx + 8u), 76u, 30u, 104u, C_DARK);
            mna_gfx_draw_rect(g, (uint16_t)(sx + 8u), 76u, 30u, 104u, C_MUTED);
            uint16_t fh = (uint16_t)(((uint32_t)mixes[i] * 98u) / 100u);
            if (fh > 0u) {
                mna_gfx_fill_rect(g, (uint16_t)(sx + 11u), (uint16_t)(76u + 101u - fh), 24u, fh, fcol[i]);
            }
            char vbuf[8];
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)mixes[i]);
            mna_gfx_draw_text(g, (uint16_t)(sx + 8u), 186u, vbuf, active ? C_TXT : C_MUTED, C_PANEL, 1u);
            char kb[4];
            snprintf(kb, sizeof(kb), "K%u", (unsigned)(i + 1u));
            mna_gfx_draw_text(g, (uint16_t)(sx + 16u), 199u, kb, C_GOLD, C_PANEL, 1u);
        }
        draw_footer(g, ui, eng, "SEL:FX 1-5  K1-4:MIX (0=OFF)");
        return;
    }

    /* Pages 1/5..4/5 */
    mna_gfx_fill_rect(g, 6u, 26u, 228u, 192u, C_PANEL);
    mna_gfx_draw_rect(g, 6u, 26u, 228u, 192u, C_CYAN);
    char wtitle[28];
    snprintf(wtitle, sizeof(wtitle), "%s (%u/5)", k_fx_names[ui->fx_subpage], (unsigned)(ui->fx_subpage + 1u));
    mna_gfx_draw_text(g, 16u, 32u, wtitle, C_ACID, C_PANEL, 1u);

    const char *pl[4] = { "P1", "P2", "P3", "MIX" };
    char pv[4][16];
    uint16_t pp[4] = { 0, 0, 0, 0 };
    uint16_t col = C_CYAN;
    bool fx_on = false;

    if (ui->fx_subpage == 0u) {
        col = C_CYAN; fx_on = (fx->flt_mix > 0u);
        pl[0] = "K1 CUTOFF"; pl[1] = "K2 RESON"; pl[2] = "K3 DRIVE"; pl[3] = "K4 MIX";
        snprintf(pv[0], sizeof(pv[0]), "%s %u", fx->flt_cutoff < 50u ? "LP" : (fx->flt_cutoff > 50u ? "HP" : "BYP"), (unsigned)fx->flt_cutoff);
        snprintf(pv[1], sizeof(pv[1]), "%u%%", (unsigned)fx->flt_res);
        snprintf(pv[2], sizeof(pv[2]), "%u%%", (unsigned)fx->flt_tone);
        snprintf(pv[3], sizeof(pv[3]), "%u%%", (unsigned)fx->flt_mix);
        pp[0] = fx->flt_cutoff; pp[1] = fx->flt_res; pp[2] = fx->flt_tone; pp[3] = fx->flt_mix;
    } else if (ui->fx_subpage == 1u) {
        col = C_PINK; fx_on = (fx->sat_mix > 0u);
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
        col = C_PURPLE; fx_on = (fx->rev_mix > 0u);
        pl[0] = "K1 DECAY"; pl[1] = "K2 DAMP"; pl[2] = "K3 SIZE"; pl[3] = "K4 MIX";
        snprintf(pv[0], sizeof(pv[0]), "%u%%", (unsigned)fx->rev_decay);
        snprintf(pv[1], sizeof(pv[1]), "%u%%", (unsigned)fx->rev_damp);
        snprintf(pv[2], sizeof(pv[2]), "%u%%", (unsigned)fx->rev_size);
        snprintf(pv[3], sizeof(pv[3]), "%u%%", (unsigned)fx->rev_mix);
        pp[0] = fx->rev_decay; pp[1] = fx->rev_damp; pp[2] = fx->rev_size; pp[3] = fx->rev_mix;
    }

    for (uint8_t i = 0u; i < 4u; ++i) {
        uint16_t ry = (uint16_t)(48u + i * 36u);
        mna_gfx_draw_text(g, 16u, ry, pl[i], C_TXT, C_PANEL, 1u);
        mna_gfx_draw_text(g, 150u, ry, pv[i], (i == 3u && !fx_on) ? C_MUTED : col, C_PANEL, 1u);
        mna_gfx_fill_rect(g, 16u, (uint16_t)(ry + 11u), 208u, 15u, C_DARK);
        mna_gfx_draw_rect(g, 16u, (uint16_t)(ry + 11u), 208u, 15u, C_MUTED);
        uint16_t fw = (uint16_t)(((uint32_t)(pp[i] > 100u ? 100u : pp[i]) * 202u) / 100u);
        if (fw > 0u) mna_gfx_fill_rect(g, 19u, (uint16_t)(ry + 14u), fw, 9u, (i == 3u && !fx_on) ? C_MUTED : col);
    }

    mna_gfx_draw_text(g, 16u, 198u, fx_on ? "STATUS: ACTIVE" : "STATUS: AUTO-BYPASS (0%)",
                      fx_on ? C_ACID : C_MUTED, C_PANEL, 1u);
    draw_footer(g, ui, eng, "SELECT:FX 1-5  HOME:MIXER");
}

static void draw_step_cell(mna_gfx_t *g, const mna_engine_t *eng, uint8_t trk,
                           uint8_t page, uint8_t slot, uint8_t play_step, uint8_t sel_step)
{
    uint8_t stp = (uint8_t)(page * 16u + slot);
    uint8_t len = eng->project.tracks[trk].length;
    uint16_t col = (uint16_t)(slot & 7u);
    uint16_t row = (uint16_t)(slot >> 3);
    uint16_t x = (uint16_t)(8u + col * 28u);
    uint16_t y = (uint16_t)(60u + row * 34u);

    const mna_scene_t *sc = &eng->project.scenes[eng->project.active_scene % MNA_NUM_SCENES];
    bool active = false, accent = false, slide = false;
    if (trk == MNA_TRK_DRUMS) {
        active = (sc->drums[stp].mask != 0u);
        accent = (sc->drums[stp].accent_mask != 0u);
        slide  = (sc->drums[stp].mask & MNA_DRUM_BIT_CLAP) != 0u;
    } else {
        const mna_mel_step_t *ms = (trk == MNA_TRK_ACID_A) ? &sc->acid_a[stp]
                                 : ((trk == MNA_TRK_ACID_B) ? &sc->acid_b[stp] : &sc->rave_hi[stp]);
        active = ((ms->flags & MNA_STEP_GATE) != 0u) && (ms->note > 0u);
        slide  = (ms->flags & MNA_STEP_SLIDE) != 0u;
        accent = (ms->flags & MNA_STEP_ACCENT) != 0u;
    }

    bool in_loop = (stp < len);
    bool is_play = (stp == play_step);
    bool is_sel  = (stp == sel_step);
    uint16_t bg = in_loop ? (active ? (accent ? C_PINK : k_trk_col[trk]) : C_DARK) : 0x0801u;
    mna_gfx_fill_rect(g, x, y, 25u, 30u, bg);
    mna_gfx_draw_rect(g, x, y, 25u, 30u, is_play ? C_GOLD : (is_sel ? C_TXT : (in_loop ? C_MUTED : C_SCAN)));
    if (slide && active) mna_gfx_fill_rect(g, (uint16_t)(x + 4u), (uint16_t)(y + 23u), 17u, 3u, C_CYAN);
    if (is_play) mna_gfx_fill_rect(g, (uint16_t)(x + 4u), (uint16_t)(y + 3u), 17u, 3u, C_TXT);
}

static void render_track_page(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    uint8_t trk = ui->selected_track % MNA_NUM_TRACKS;
    const mna_track_cfg_t *tc = &eng->project.tracks[trk];
    char tag[10];
    snprintf(tag, sizeof(tag), "P%u/%u", (unsigned)(ui->step_page + 1u), (unsigned)((tc->length + 15u) / 16u));
    draw_top_bar(g, eng, "TRACK LAB", tag);

    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        uint16_t px = (uint16_t)(8u + t * 57u);
        bool sel = (t == trk);
        uint16_t bg = sel ? k_trk_col[t] : (eng->project.tracks[t].mute ? C_DARK : C_PANEL);
        mna_gfx_fill_rect(g, px, 25u, 53u, 15u, bg);
        mna_gfx_draw_rect(g, px, 25u, 53u, 15u, sel ? C_TXT : C_MUTED);
        mna_gfx_draw_text(g, (uint16_t)(px + 5u), 29u, mna_track_name(t), sel ? C_BG : C_TXT, bg, 1u);
    }

    char hdr[36];
    snprintf(hdr, sizeof(hdr), "%s  LEN:%u", mna_preset_name(trk, tc->preset), (unsigned)tc->length);
    mna_gfx_draw_text(g, 8u, 45u, hdr, k_trk_col[trk], C_BG, 1u);

    uint8_t ps = current_play_step(eng, trk);
    for (uint8_t s = 0u; s < 16u; ++s) {
        draw_step_cell(g, eng, trk, ui->step_page, s, ps, ui->selected_step);
    }

    mna_gfx_fill_rect(g, 8u, 132u, 224u, 85u, C_PANEL);
    mna_gfx_draw_rect(g, 8u, 132u, 224u, 85u, k_trk_col[trk]);
    for (uint8_t k = 0u; k < 4u; ++k) {
        uint16_t ry = (uint16_t)(138u + k * 19u);
        char ml[10];
        snprintf(ml, sizeof(ml), "K%u %s", (unsigned)(k + 1u), mna_param_label(trk, k));
        mna_gfx_draw_text(g, 14u, (uint16_t)(ry + 2u), ml, C_TXT, C_PANEL, 1u);
        mna_gfx_fill_rect(g, 66u, ry, 80u, 13u, C_DARK);
        mna_gfx_draw_rect(g, 66u, ry, 80u, 13u, C_MUTED);
        uint16_t fw = (uint16_t)(((uint32_t)tc->p[k] * 74u) / 100u);
        if (fw > 0u) mna_gfx_fill_rect(g, 69u, (uint16_t)(ry + 3u), fw, 7u, k_trk_col[trk]);
        char vb[6];
        snprintf(vb, sizeof(vb), "%3u", (unsigned)tc->p[k]);
        mna_gfx_draw_text(g, 150u, (uint16_t)(ry + 2u), vb, C_GOLD, C_PANEL, 1u);
    }
    draw_blob_pod(g, 178u, 155u, ui, eng);

    draw_footer(g, ui, eng, "2-5:VARY 8-11:MUTE/SND PRE:SND");
}

static void render_about_page(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    draw_top_bar(g, eng, "ABOUT V2", "FM1");
    mna_gfx_draw_text(g, 24u, 28u, "MOONACID V" MNA_VERSION_STRING, C_ACID, C_BG, 2u);
    mna_gfx_draw_text(g, 42u, 48u, MNA_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
    mna_gfx_draw_qr(g, 54u, 62u, 4u, MNA_ABOUT_PROJECT_URL);
    mna_gfx_draw_text(g, 34u, 204u, "AUDIOTECH.PROJETOPRIMATA.COM", C_TXT, C_BG, 1u);
    draw_footer(g, ui, eng, "HOME:MIXER  FX:GLOBAL  REC:CHOP");
}

static void render_screensaver(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    draw_space_bg(g);
    draw_brackets(g, 4u, 4u, MNA_UI_W - 8u, MNA_UI_H - 8u, 14u, C_CYAN);
    char hud[32];
    snprintf(hud, sizeof(hud), "MOONACID %u BPM %s %s",
             (unsigned)eng->project.bpm, mna_note_name_pc(eng->harmony.root_pc), mna_scale_short(eng->harmony.scale));
    mna_gfx_draw_text(g, 14u, 10u, hud, C_ACID, C_BG, 1u);

    const uint16_t vx = 12u, vy = 28u, vw = 216u, vh = 124u;
    mna_gfx_fill_rect(g, vx, vy, vw, vh, C_PANEL);
    mna_gfx_draw_rect(g, vx, vy, vw, vh, C_CYAN);
    mna_gfx_fill_rect(g, (uint16_t)(vx + 1u), (uint16_t)(vy + vh / 2u), (uint16_t)(vw - 2u), 1u, C_SCAN);

    int prev_y = (int)(vy + vh / 2u);
    for (uint16_t i = 0u; i < 64u; ++i) {
        float s = eng->mixer.scope[(eng->mixer.scope_w + i) & 63u];
        int ny = (int)(vy + vh / 2u) - (int)(s * 48.0f);
        if (ny < (int)vy + 4) ny = (int)vy + 4;
        if (ny > (int)(vy + vh) - 4) ny = (int)(vy + vh) - 4;
        int x0 = (int)(vx + 8u + i * 3u);
        uint16_t col = (s > 0.55f || s < -0.55f) ? C_PINK : C_ACID;
        mna_gfx_draw_line(g, x0, prev_y, x0 + 3, ny, col);
        prev_y = ny;
    }

    draw_acid_blob(g, 192u, 60u, ui->anim_frame,
                   eng->mixer.peak[MNA_TRK_DRUMS], eng->mixer.peak[MNA_TRK_ACID_A],
                   eng->project.tracks[MNA_TRK_ACID_A].p[0], eng->project.tracks[MNA_TRK_ACID_A].p[1],
                   eng->seq.last_acid_accent, eng->seq.last_acid_slide,
                   (ui->chop_key_mask != 0u), eng->seq.playing);

    /* 4-Track VFD Level Bars */
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        uint16_t bx = (uint16_t)(22u + t * 52u);
        int segs = (int)(mna_clampf(eng->mixer.peak[t], 0.0f, 1.0f) * 8.0f + 0.2f);
        if (segs > 8) segs = 8;
        for (int s = 0; s < 8; ++s) {
            uint16_t sy = (uint16_t)(204u - s * 6u);
            uint16_t scol = (s >= 6) ? C_PINK : ((s >= 4) ? C_GOLD : k_trk_col[t]);
            mna_gfx_fill_rect(g, bx, sy, 36u, 4u, (s < segs) ? scol : C_DARK);
        }
        mna_gfx_draw_text(g, (uint16_t)(bx + 8u), 212u, mna_track_short(t), k_trk_col[t], C_BG, 1u);
    }
}

void mna_ui_render(mna_ui_t *ui, const mna_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;
    mna_gfx_t *g = &ui->gfx;

    if (ui->page == MNA_PAGE_SCREENSAVER) {
        if (ui->needs_full_redraw || ui->anim_dirty) {
            render_screensaver(g, ui, eng);
            ui->needs_full_redraw = false;
            ui->anim_dirty = false;
        }
        return;
    }

    /* Fast dirty-rect partial update path (keeps SPI LCD overhead tiny on FM-1!) */
    if (!ui->needs_full_redraw) {
        if (ui->hold_overlay_visible && ui->anim_dirty) {
            draw_hold_ring_modal(g, ui);
            ui->anim_dirty = false;
            return;
        }
        if (eng->seq.playing != ui->last_playing || (eng->project.auto_mode != 0u) != ui->last_auto_mode) {
            ui->last_playing   = eng->seq.playing;
            ui->last_auto_mode = (eng->project.auto_mode != 0u);
            ui->needs_full_redraw = true;
        }
        if (!ui->needs_full_redraw) {
            if (ui->page == MNA_PAGE_SPLASH && ui->anim_dirty) {
                mna_gfx_fill_rect(g, 88u, 22u, 64u, 46u, C_BG);
                draw_acid_blob(g, 120u, 48u, ui->anim_frame, 0.35f, 0.25f, 65u, 60u,
                               ((ui->anim_frame >> 4) & 3u) == 0u, false, false, true);
                ui->anim_dirty = false;
            } else if (ui->page == MNA_PAGE_MIXER && ui->anim_dirty) {
                for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
                    uint8_t px = (uint8_t)(mna_clampf(eng->mixer.peak[t], 0.0f, 1.0f) * 76.0f);
                    if (px != ui->last_vu_px[t]) {
                        draw_mixer_vu_bar(g, t, px);
                        ui->last_vu_px[t] = px;
                    }
                }
                draw_blob_pod(g, 11u, 179u, ui, eng);
                ui->anim_dirty = false;
            } else if (ui->page == MNA_PAGE_TRACK) {
                uint8_t trk = ui->selected_track % MNA_NUM_TRACKS;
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
                    draw_blob_pod(g, 178u, 155u, ui, eng);
                    ui->anim_dirty = false;
                }
            }
            return;
        }
    }

    /* Full screen redraw */
    if (ui->page == MNA_PAGE_SPLASH) {
        draw_orbital_moon_bg(g);
        draw_brackets(g, 6u, 6u, MNA_UI_W - 12u, MNA_UI_H - 12u, 16u, C_CYAN);
        draw_acid_blob(g, 120u, 48u, ui->anim_frame, 0.35f, 0.25f, 65u, 60u, false, false, false, true);
        mna_gfx_fill_rect(g, 24u, 78u, 192u, 42u, C_BG);
        mna_gfx_draw_rect(g, 24u, 78u, 192u, 42u, C_PINK);
        mna_gfx_draw_text(g, 48u, 85u, "MOONACID", C_ACID, C_BG, 3u);
        mna_gfx_draw_text(g, 34u, 128u, "ORBITAL ACID + CHOP V2.0", C_CYAN, C_BG, 1u);
        mna_gfx_draw_text(g, 30u, 142u, "DRUM + ACID A + B + RAVE", C_PINK, C_BG, 1u);
        mna_gfx_fill_rect(g, 36u, 162u, 168u, 20u, C_PINK);
        mna_gfx_draw_text(g, 44u, 169u, "PRESS ANY KEY TO START", C_TXT, C_PINK, 1u);
        mna_gfx_draw_text(g, 44u, 212u, MNA_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
        ui->needs_full_redraw = false;
        ui->anim_dirty = false;
        ui->last_playing = eng->seq.playing;
        return;
    }

    draw_space_bg(g);
    if (ui->page == MNA_PAGE_MIXER) {
        render_mixer_page(g, ui, eng);
    } else if (ui->page == MNA_PAGE_MAIN) {
        render_main_page(g, ui, eng);
    } else if (ui->page == MNA_PAGE_FX) {
        render_fx_page(g, ui, eng);
    } else if (ui->page == MNA_PAGE_CHOP) {
        render_chop_page(g, ui, eng);
    } else if (ui->page == MNA_PAGE_ABOUT) {
        render_about_page(g, ui, eng);
    } else {
        render_track_page(g, ui, eng);
    }

    draw_hold_ring_modal(g, ui);
    ui->last_playing   = eng->seq.playing;
    ui->last_auto_mode = (eng->project.auto_mode != 0u);
    ui->needs_full_redraw = false;
    ui->anim_dirty = false;
}

/* ==================== 41 PHYSICAL HARDWARE LEDs ==================== */

uint8_t mna_ui_btn_led(const mna_ui_t *ui, const mna_engine_t *eng, uint16_t btn_id)
{
    if (!ui || !eng || btn_id >= MNA_BTN_COUNT) return 0u;
    switch (btn_id) {
    case MNA_BTN_OCT_PLUS:
        if (!eng->seq.playing) return 1u;
        return ((eng->seq.total_steps & 3u) == 0u) ? 3u : 2u;
    case MNA_BTN_FX:   return (ui->page == MNA_PAGE_FX) ? 3u : 1u;
    case MNA_BTN_HOME: return (ui->page == MNA_PAGE_MIXER || ui->page == MNA_PAGE_MAIN) ? 3u : 1u;
    case MNA_BTN_GLO:  return eng->project.auto_mode ? 3u : 1u;
    case MNA_BTN_REC:  return (ui->page == MNA_PAGE_CHOP || ui->chop_key_mask != 0u) ? 3u : 1u;
    case MNA_BTN_SEL:  case MNA_BTN_ENV: case MNA_BTN_LFO: case MNA_BTN_EDIT:
        return ((uint8_t)(btn_id - MNA_BTN_SEL) == ui->selected_track) ? 3u : 1u;
    case MNA_BTN_SAVE: case MNA_BTN_ARP: case MNA_BTN_SEQ: case MNA_BTN_PLAY: {
        uint8_t t = (uint8_t)(btn_id - MNA_BTN_SAVE);
        if (eng->project.tracks[t].mute) return 0u;
        return (t == ui->selected_track) ? 2u : 1u;
    }
    default: return 1u;
    }
}

uint8_t mna_ui_key_led(const mna_ui_t *ui, const mna_engine_t *eng, uint16_t key_id)
{
    if (!ui || !eng || key_id >= 27u) return 0u;
    if (ui->chop_key_mask & (1u << key_id)) return 3u;
    bool is_blk = (mna_key_to_black_idx(key_id) >= 0);
    if (ui->page == MNA_PAGE_CHOP) return is_blk ? 2u : 1u;
    return is_blk ? 1u : 0u;
}
