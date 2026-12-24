/* MoonDrum 240x240 RGB565 Performance-First UI (Dirty-Rect, Hold/Combo, Global Mixer, Length, Random/Variation) */
#include "md/ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define C_BG      0x0841u /* Deep industrial charcoal */
#define C_PANEL   0x18C3u /* Dark steel panel */
#define C_HDR     0x2104u /* Header / footer strip */
#define C_DARK    0x1082u /* Subtle recessed bar background */
#define C_ORANGE  0xFC00u /* Classic drum-machine orange */
#define C_AMBER   0xFDE0u /* Warm amber */
#define C_RED     0xF800u /* Step group 1..4 / REC / Mute */
#define C_CYAN    0x07BFu /* Laser cyan */
#define C_GREEN   0x3FF0u /* Play / Active / Solo */
#define C_TXT     0xFFFFu /* Crisp white */
#define C_MUTED   0x738Eu /* Steel gray */

static const char *k_pages[MD_PAGE_COUNT] = {
    "SPLASH", "STEPS", "VOICE", "MIXER", "CHOP_FX", "MAIN", "FX", "PERF", "LIVE", "SONG", "LENGTH", "GLOBAL", "ABOUT", "SCOPE"
};
static const char *k_chars[MD_CHAR_COUNT] = { "808", "909", "HYB" };
static const char *k_scales[MD_SCALE_COUNT] = { "1/16", "1/8T", "1/16T", "1/32" };
static const char *k_live_rows[5] = { "VOL", "REV", "LPF", "SAT", "DLY" };
static const char *k_dly_divs[5] = { "1/16", "1/8D", "1/8", "3/16", "1/4" };
static const uint8_t k_live_mute_keys[4] = { 4, 6, 7, 9 };
static const uint8_t k_live_solo_keys[4] = { 3, 5, 8, 10 };
static const uint8_t k_len_presets[8] = { 4u, 8u, 12u, 16u, 24u, 32u, 48u, 64u };

static bool is_chop_page(md_ui_page_t p)
{
    return (p == MD_PAGE_CHOP || p == MD_PAGE_MIXER || p == MD_PAGE_FX || p == MD_PAGE_LIVE);
}

static void clear_chop_keys(md_ui_t *ui, md_engine_t *eng)
{
    if (!ui || !eng) return;
    if (ui->chop_key_mask != 0u || ui->chop_white < 16u || ui->chop_black < 11u) {
        ui->chop_key_mask = 0u;
        ui->chop_white = 255u;
        ui->chop_black = 255u;
        (void)md_engine_post_chop_keys(eng, 0u, 255u, 255u);
    }
}

/* Physical M-VAVE FM-1 27-key layout (F3=0 .. G5=26):
 * 16 white keys (bottom row) = 16 step sequencer pads
 * 11 black keys (top row)    = OP1..OP6, PIT, GLO (8 instruments) + MONO (/2), POLY (x2), [last] (PAGE/MUTE) */
static const uint8_t k_white_keys[16] = {
    0u, 2u, 4u, 6u, 7u, 9u, 11u, 12u, 14u, 16u, 18u, 19u, 21u, 23u, 24u, 26u
};
static const uint8_t k_inst_keys[8] = {
    1u, 3u, 5u, 8u, 10u, 13u, 15u, 17u
};
static const uint8_t k_inst_tracks[8] = {
    MD_TRK_BD, MD_TRK_CP, MD_TRK_SD, MD_TRK_CH,
    MD_TRK_OH, MD_TRK_CY, MD_TRK_CB, MD_TRK_RS
};
static const char *k_inst_names[8] = {
    "KICK", "CLAP", "SNARE", "CL.HAT", "OP.HAT", "RIDE", "CRASH", "RIM"
};
static const char *k_inst_short[8] = {
    "BD", "CP", "SD", "CH", "OH", "RD", "CR", "RM"
};
static const char *k_inst_keylbl[8] = {
    "OP1", "OP2", "OP3", "OP4", "OP5", "OP6", "PIT", "GLO"
};
#define MD_KEY_MONO      20u
#define MD_KEY_POLY      22u
#define MD_KEY_PAGE_MUTE 25u
#define MD_PRESETS_PER_INST 6u
#define MD_RECIPES_PER_INST 8u

typedef struct {
    const char *name;
    uint8_t     character;
    uint8_t     alt_voice;
    int8_t      tune;
    uint8_t     decay;
    uint8_t     tone;
    uint8_t     warm;
    uint8_t     send_dly;
    uint8_t     send_rev;
} md_inst_preset_t;

/* 48 handcrafted per-instrument presets (8 instruments x 6 presets) */
static const md_inst_preset_t k_inst_presets[8][MD_PRESETS_PER_INST] = {
    /* 0: KICK (OP1 -> BD) */
    {
        { "808 SUB",    MD_CHAR_808,    0u, -2, 82u, 38u, 28u,  0u,  0u },
        { "909 PUNCH",  MD_CHAR_909,    0u,  0, 52u, 76u, 22u,  0u,  0u },
        { "TECHNO KCK", MD_CHAR_HYBRID, 0u,  2, 60u, 82u, 48u,  0u,  4u },
        { "MIAMI BOOM", MD_CHAR_808,    0u, -5, 95u, 30u, 35u,  0u,  0u },
        { "WARM TAPE",  MD_CHAR_HYBRID, 0u, -1, 66u, 52u, 68u,  0u,  6u },
        { "HARD CLUB",  MD_CHAR_909,    0u,  4, 44u, 90u, 75u,  0u,  0u }
    },
    /* 1: CLAP (OP2 -> CP) */
    {
        { "808 CLAP",   MD_CHAR_808,    0u,  0, 58u, 58u, 15u, 10u, 24u },
        { "909 SNAP",   MD_CHAR_909,    0u,  2, 46u, 78u, 20u,  8u, 20u },
        { "WIDE HALL",  MD_CHAR_HYBRID, 0u, -2, 74u, 64u, 26u, 24u, 48u },
        { "TIGHT DRY",  MD_CHAR_909,    0u,  5, 28u, 82u, 12u,  0u,  4u },
        { "TAPE CRUSH", MD_CHAR_808,    0u, -4, 62u, 46u, 72u, 16u, 18u },
        { "MARACAS",    MD_CHAR_808,    1u,  2, 34u, 70u, 10u, 14u, 10u }
    },
    /* 2: SNARE (OP3 -> SD) */
    {
        { "909 CRACK",  MD_CHAR_909,    0u,  1, 48u, 74u, 22u,  0u, 22u },
        { "808 SNARE",  MD_CHAR_808,    0u, -2, 54u, 52u, 18u,  0u, 18u },
        { "TIGHT TRAP", MD_CHAR_909,    0u,  6, 30u, 86u, 28u,  6u, 12u },
        { "FAT BOOM",   MD_CHAR_HYBRID, 0u, -4, 66u, 62u, 55u,  0u, 28u },
        { "DUB VERB",   MD_CHAR_808,    0u, -1, 60u, 68u, 32u, 38u, 52u },
        { "OVERDRIVE",  MD_CHAR_HYBRID, 0u,  3, 44u, 88u, 80u,  8u, 16u }
    },
    /* 3: CL.HAT (OP4 -> CH) */
    {
        { "808 TICK",   MD_CHAR_808,    0u,  0, 24u, 56u,  8u,  0u,  0u },
        { "909 CRISP",  MD_CHAR_909,    0u,  2, 28u, 76u, 10u,  0u,  4u },
        { "TIGHT METL", MD_CHAR_HYBRID, 0u,  6, 16u, 88u, 18u,  8u,  0u },
        { "DUSTY LOFI", MD_CHAR_808,    0u, -6, 30u, 34u, 62u,  6u, 10u },
        { "BRIGHT SIZ", MD_CHAR_909,    0u,  5, 36u, 94u, 14u,  0u,  8u },
        { "DARK CLUB",  MD_CHAR_HYBRID, 0u, -4, 22u, 48u, 38u, 12u,  6u }
    },
    /* 4: OP.HAT (OP5 -> OH) */
    {
        { "909 OPEN",   MD_CHAR_909,    0u,  0, 68u, 74u, 12u,  0u,  8u },
        { "808 SIZZLE", MD_CHAR_808,    0u,  0, 74u, 58u, 10u,  0u,  6u },
        { "LONG WASH",  MD_CHAR_909,    0u, -2, 92u, 80u, 18u, 10u, 22u },
        { "SHORT BARK", MD_CHAR_HYBRID, 0u,  3, 42u, 82u, 24u,  0u,  4u },
        { "DARK TAPE",  MD_CHAR_808,    0u, -5, 66u, 38u, 60u,  8u, 16u },
        { "CLUB CUT",   MD_CHAR_909,    0u,  4, 58u, 92u, 30u,  0u, 10u }
    },
    /* 5: RIDE (OP6 -> CY alt=1) */
    {
        { "909 RIDE",   MD_CHAR_909,    1u,  0, 78u, 68u, 12u,  0u, 20u },
        { "808 CYMBAL", MD_CHAR_808,    1u, -2, 84u, 54u, 16u,  0u, 18u },
        { "JAZZ PING",  MD_CHAR_HYBRID, 1u,  5, 62u, 80u, 10u,  8u, 28u },
        { "DARK WASH",  MD_CHAR_808,    1u, -6, 90u, 40u, 48u,  6u, 32u },
        { "TECHNO RD",  MD_CHAR_909,    1u,  3, 56u, 88u, 36u,  0u, 14u },
        { "BRIGHT TOP", MD_CHAR_909,    1u,  7, 72u, 95u, 20u, 12u, 24u }
    },
    /* 6: CRASH (PIT -> CB alt=1) */
    {
        { "909 CRASH",  MD_CHAR_909,    1u,  0, 82u, 72u, 14u,  0u, 32u },
        { "808 SPLASH", MD_CHAR_808,    1u,  2, 68u, 60u, 18u,  6u, 26u },
        { "DARK TRASH", MD_CHAR_HYBRID, 1u, -5, 76u, 48u, 62u,  8u, 30u },
        { "LONG SHIM",  MD_CHAR_909,    1u,  4, 96u, 86u, 16u, 12u, 44u },
        { "SHORT HIT",  MD_CHAR_909,    1u,  6, 44u, 82u, 24u,  0u, 14u },
        { "808 COWBEL", MD_CHAR_808,    0u,  0, 48u, 60u, 22u, 18u, 12u }
    },
    /* 7: RIM (GLO -> RS) */
    {
        { "808 RIM",    MD_CHAR_808,    0u,  0, 30u, 64u, 16u, 22u, 10u },
        { "909 STICK",  MD_CHAR_909,    0u,  2, 26u, 78u, 18u, 16u, 12u },
        { "WOOD CLAVE", MD_CHAR_808,    1u,  0, 34u, 68u, 10u, 28u, 14u },
        { "DUB PING",   MD_CHAR_HYBRID, 0u, -3, 42u, 72u, 36u, 54u, 36u },
        { "DRY CLICK",  MD_CHAR_909,    0u,  7, 16u, 86u, 20u,  0u,  0u },
        { "HIGH BLOCK", MD_CHAR_808,    1u,  5, 28u, 76u, 28u, 24u, 16u }
    }
};

typedef struct {
    const char *name;
    const char *steps16; /* 16-step pattern string: X=accent, x=hit, o=ghost, f=flam, 2=2x ratch, .=rest */
} md_track_recipe_t;

/* 64 classic drum-machine recipes (8 per instrument) for OCT+ (new pattern) & OCT- (alter) */
static const md_track_recipe_t k_inst_recipes[8][MD_RECIPES_PER_INST] = {
    /* 0: KICK */
    {
        { "4-ON-FLOOR", "X...X...X...X..." },
        { "ELECTRO",    "X.....x...x....." },
        { "BOOM BAP",   "X..o...o..X....." },
        { "SYNCOPATED", "X..x..X...x..o.." },
        { "TWO-STEP",   "X.........X....." },
        { "MIAMI BASS", "X..x..X..oX..o.." },
        { "TECHNO DRV", "X...X...X...X.o." },
        { "DUB 1-DROP", "........X......." }
    },
    /* 1: CLAP */
    {
        { "BACKBEAT",   "....X.......X..." },
        { "GHOST TAIL", "....X.......X..o" },
        { "DOUBLE 16",  "....X.......X.x." },
        { "SYNC POP",   "....x..o....X..." },
        { "HALF-TIME",  "........X......." },
        { "LATIN SYNC", "...x..x.....x..o" },
        { "TRAP ROLL",  "....X.......X.2." },
        { "OFFBEAT",    "..x...x...x...x." }
    },
    /* 2: SNARE */
    {
        { "BACKBEAT",   "....X.......X..." },
        { "BREAKBEAT",  "....X..o.o..X..o" },
        { "BOOM BAP",   "....X.......X.o." },
        { "GHOST FUNK", ".o..X..o.o..X..." },
        { "D&B 2-STEP", "....X......oX..." },
        { "MARCH ROLL", "....X.......X.f." },
        { "HALF-TIME",  "........X.....o." },
        { "CLUB FILL",  "....X.......x2x2" }
    },
    /* 3: CL.HAT */
    {
        { "8TH PULSE",  "x.x.x.x.x.x.x.x." },
        { "16TH DRIVE", "xoxXxoxXxoxXxoxX" },
        { "OFFBEAT",    "..x...x...x...x." },
        { "TRAP RATCH", "xxxx2xxx2xxx2x4x" },
        { "SWING SKIP", "x.oxx.oxx.oxx.ox" },
        { "HOUSE 16S",  "x.o.x.o.x.o.x.o." },
        { "GALLOP",     "x.xxx.xxx.xxx.xx" },
        { "MINIMAL",    "x...o.x.x...o.x." }
    },
    /* 4: OP.HAT */
    {
        { "HOUSE OFF",  "..X...X...X...X." },
        { "UPBEAT 8",   "..o.......o....." },
        { "LAST STEP",  "..............X." },
        { "SYNC LIFT",  "......X.......X." },
        { "TECHNO OFF", "..x...x...x...x." },
        { "DOUBLE OP",  "..o...X...o...X." },
        { "DISCO",      "..x...x...x..ox." },
        { "SPARSE",     "..........o....." }
    },
    /* 5: RIDE */
    {
        { "8TH RIDE",   "x.o.x.o.x.o.x.o." },
        { "TECHNO OFF", "..X...X...X...X." },
        { "JAZZ SPANG", "X...x..oX...x..o" },
        { "4-FLOOR RD", "X...X...X...X..." },
        { "16TH SHIM",  "xoxoxoxoxoxoxoxo" },
        { "BELL SYNC",  "X..o..x...X..o.." },
        { "HALF BAR",   "X.......X......." },
        { "DRIVE BELL", "x.X.x.X.x.X.x.X." }
    },
    /* 6: CRASH */
    {
        { "BAR 1 HIT",  "X..............." },
        { "1 & 9 HIT",  "X.......x......." },
        { "BUILD END",  "..............X." },
        { "OFF CRASH",  "....X..........." },
        { "HALFTIME",   "........X......." },
        { "DOUBLE 1",   "X.o............." },
        { "SYNC PEAK",  "X.........o....." },
        { "ACCENT 1&5", "X...o..........." }
    },
    /* 7: RIM */
    {
        { "SON CLAVE",  "X..x..x...x.x..." },
        { "BOSSA CLV",  "X..x..x...x..x.." },
        { "DUB 1-DROP", "........X......." },
        { "AFRO 3-2",   "X..x..x.x..x..x." },
        { "TECHNO RIM", ".o....x...o....x" },
        { "OFFBEAT",    "...o.......o...." },
        { "SYNC TICK",  "..x..o..x..o..x." },
        { "MINIMAL",    "....o.......x..." }
    }
};

static int key_to_white_idx(uint16_t key_id)
{
    for (int i = 0; i < 16; ++i) {
        if (k_white_keys[i] == key_id) return i;
    }
    return -1;
}

static int key_to_inst_idx(uint16_t key_id)
{
    for (int i = 0; i < 8; ++i) {
        if (k_inst_keys[i] == key_id) return i;
    }
    return -1;
}

static int track_to_inst_idx(uint8_t trk)
{
    for (int i = 0; i < 8; ++i) {
        if (k_inst_tracks[i] == trk) return i;
    }
    return -1;
}

static const char *groove_label(uint8_t swing)
{
    if (swing <= 50u) return "STRT";
    if (swing <= 54u) return "LGHT";
    if (swing <= 59u) return "MPC";
    if (swing <= 64u) return "SHFL";
    if (swing <= 70u) return "HEVY";
    return "DRNK";
}

static void apply_inst_preset(md_engine_t *eng, int inst_idx, uint8_t pidx)
{
    if (!eng || inst_idx < 0 || inst_idx >= 8) return;
    pidx %= MD_PRESETS_PER_INST;
    uint8_t trk = k_inst_tracks[inst_idx];
    md_voice_params_t *vp = &eng->project.voices[trk];
    const md_inst_preset_t *pr = &k_inst_presets[inst_idx][pidx];
    vp->character   = pr->character;
    vp->alt_voice   = pr->alt_voice;
    vp->tune        = pr->tune;
    vp->decay       = pr->decay;
    vp->tone        = pr->tone;
    vp->warm        = pr->warm;
    vp->send_delay  = pr->send_dly;
    vp->send_reverb = pr->send_rev;
    vp->preset_idx  = pidx;
}

static void write_recipe_to_track(md_part_t *pt, uint8_t trk, const char *pat16, uint8_t extra_flags)
{
    if (!pt || trk >= MD_NUM_TRACKS || !pat16) return;
    uint8_t tlen = pt->track_len[trk];
    if (tlen < 4u || tlen > MD_MAX_STEPS) tlen = 8u;
    memset(pt->grid[trk], 0, sizeof(pt->grid[trk]));
    for (uint8_t s = 0u; s < tlen; ++s) {
        char c = pat16[s % 16u];
        if (c == '.' || c == '\0') continue;
        uint8_t v = 104u;
        uint8_t f = extra_flags;
        uint8_t r = 1u;
        if (c == 'X') { v = 124u; f |= MD_STEP_ACCENT; }
        else if (c == 'x') { v = 102u; }
        else if (c == 'o') { v = 68u; }
        else if (c == 'f') { v = 108u; f |= MD_STEP_FLAM; }
        else if (c == '2') { v = 96u; r = 2u; }
        else if (c == '4') { v = 92u; r = 4u; }
        pt->grid[trk][s] = md_make_step(v, f, r, 100u, 0u);
    }
}

static void generate_random_track(md_ui_t *ui, md_engine_t *eng);

static void apply_new_track_recipe(md_ui_t *ui, md_engine_t *eng)
{
    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
    int inst = track_to_inst_idx(trk);
    md_engine_save_undo(eng, ui->edit_part);
    if (inst >= 0) {
        uint8_t ridx = (uint8_t)((ui->track_recipe_idx[trk] + 1u) % MD_RECIPES_PER_INST);
        ui->track_recipe_idx[trk] = ridx;
        const md_track_recipe_t *rec = &k_inst_recipes[inst][ridx];
        uint8_t ef = (trk == MD_TRK_CP || trk == MD_TRK_CB) ? MD_STEP_SEND_REV
                   : ((trk == MD_TRK_RS) ? MD_STEP_SEND_DLY : 0u);
        write_recipe_to_track(pt, trk, rec->steps16, ef);
        char tbuf[32];
        snprintf(tbuf, sizeof(tbuf), "NEW %s: %s", k_inst_short[inst], rec->name);
        md_ui_toast(ui, tbuf);
    } else {
        generate_random_track(ui, eng);
        md_ui_toast(ui, "NEW TRACK PATTERN");
    }
}

static void alter_current_track_pattern(md_ui_t *ui, md_engine_t *eng)
{
    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
    uint8_t tlen = pt->track_len[trk];
    if (tlen < 4u || tlen > MD_MAX_STEPS) tlen = 8u;
    int inst = track_to_inst_idx(trk);
    const char *sname = (inst >= 0) ? k_inst_short[inst] : md_track_name(trk, eng->project.voices[trk].alt_voice != 0u);

    md_engine_save_undo(eng, ui->edit_part);

    /* Ensure track has a recipe base if completely empty before altering */
    uint32_t active_hits = 0u;
    for (uint8_t s = 0u; s < tlen; ++s) {
        if (md_step_vel(pt->grid[trk][s]) > 0u) active_hits++;
    }
    if (active_hits == 0u && inst >= 0) {
        const md_track_recipe_t *rec = &k_inst_recipes[inst][ui->track_recipe_idx[trk] % MD_RECIPES_PER_INST];
        write_recipe_to_track(pt, trk, rec->steps16, 0u);
    }

    uint8_t mode = ui->track_var_idx[trk] % 6u;
    ui->track_var_idx[trk] = (uint8_t)((mode + 1u) % 6u);
    const char *mlbl = "+SYNC";

    if (mode == 0u) {
        /* +SYNC: add classic syncopated pickup/offbeat hit */
        mlbl = "+SYNC";
        uint8_t p = (uint8_t)((tlen >= 8u ? 6u : 3u) % tlen);
        if (md_step_vel(pt->grid[trk][p]) == 0u) pt->grid[trk][p] = md_make_step(94u, 0u, 1u, 100u, 0u);
        else pt->grid[trk][(uint8_t)((tlen - 2u) % tlen)] = md_make_step(88u, 0u, 1u, 100u, 0u);
    } else if (mode == 1u) {
        /* +GHOST: add subtle ghost hit before turnaround */
        mlbl = "+GHOST";
        uint8_t p = (uint8_t)(tlen - 1u);
        pt->grid[trk][p] = md_make_step(64u, 0u, 1u, 90u, 0u);
    } else if (mode == 2u) {
        /* +ACC: boost accents on strong offbeats / downbeats */
        mlbl = "+ACCENT";
        for (uint8_t s = 0u; s < tlen; ++s) {
            uint8_t v = md_step_vel(pt->grid[trk][s]);
            if (v > 0u && ((s & 3u) == 0u || (s & 3u) == 2u)) {
                uint8_t fl = (uint8_t)((pt->grid[trk][s].vel_flags & 0xF0u) ^ MD_STEP_ACCENT);
                pt->grid[trk][s] = md_make_step(118u, fl, md_step_ratchet(pt->grid[trk][s]), 100u, 0u);
            }
        }
    } else if (mode == 3u) {
        /* +ROLL: rhythmic 2x ratchet or flam fill on final step */
        mlbl = "+ROLL";
        uint8_t p = (uint8_t)(tlen - 1u);
        if (trk == MD_TRK_SD || trk == MD_TRK_CP) {
            pt->grid[trk][p] = md_make_step(104u, MD_STEP_FLAM, 1u, 100u, 0u);
        } else {
            pt->grid[trk][p] = md_make_step(96u, 0u, 2u, 100u, 0u);
        }
    } else if (mode == 4u) {
        /* SHIFT: rotate track +1 step for instant polymetric groove shift */
        mlbl = "SHIFT+1";
        md_part_rotate(pt, trk, 1);
    } else {
        /* BLEND: combine with next recipe's offbeat hits */
        mlbl = "BLEND";
        if (inst >= 0) {
            uint8_t next_r = (uint8_t)((ui->track_recipe_idx[trk] + 1u) % MD_RECIPES_PER_INST);
            const char *p2 = k_inst_recipes[inst][next_r].steps16;
            for (uint8_t s = 0u; s < tlen; ++s) {
                if ((s & 1u) == 1u && p2[s % 16u] != '.') {
                    pt->grid[trk][s] = md_make_step(86u, 0u, 1u, 100u, 0u);
                }
            }
        }
    }

    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "ALT %s: %s", sname, mlbl);
    md_ui_toast(ui, tbuf);
}

static void set_global_loop_len_pow2(md_ui_t *ui, md_engine_t *eng, bool mult_up)
{
    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint8_t cur = pt->steps;
    if (cur < 4u) cur = 4u;
    if (cur > 32u) cur = 32u;

    uint8_t next = cur;
    if (mult_up) {
        if (cur < 8u) next = 8u;
        else if (cur < 16u) next = 16u;
        else next = 32u;
        if (next > cur) {
            /* If the newly revealed half is empty across all tracks, mirror the first half */
            bool second_empty = true;
            for (uint8_t t = 0u; t < MD_NUM_TRACKS && second_empty; ++t) {
                for (uint8_t s = cur; s < next; ++s) {
                    if (md_step_vel(pt->grid[t][s]) > 0u) { second_empty = false; break; }
                }
            }
            if (second_empty) {
                for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
                    for (uint8_t s = 0u; s < cur && (uint32_t)cur + s < next; ++s) {
                        pt->grid[t][cur + s] = pt->grid[t][s];
                    }
                }
            }
        }
    } else {
        if (cur > 16u) next = 16u;
        else if (cur > 8u) next = 8u;
        else next = 4u;
    }

    pt->steps = next;
    for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
        pt->track_len[t] = next;
    }
    if (next <= 16u) {
        ui->step_page = 0u;
    } else if (ui->step_page > 1u) {
        ui->step_page = 1u;
    }
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "LOOP: %u STEPS", (unsigned)next);
    md_ui_toast(ui, tbuf);
}

uint8_t md_ui_key_led(const md_ui_t *ui, const md_engine_t *eng, uint16_t raw_key)
{
    if (!ui || !eng || raw_key >= 27u) return 0u;

    /* On CHOP_FX, MIXER, FX, and LIVE pages: all 27 keys show Live CHOP performance LEDs! */
    if (is_chop_page(ui->page)) {
        if ((ui->chop_key_mask & (1u << raw_key)) != 0u) return 3u;
        int8_t wi = md_chop_key_to_white(raw_key);
        if (wi >= 0) return (ui->chop_white < 16u) ? 2u : 1u;
        int8_t bi = md_chop_key_to_black(raw_key);
        if (bi >= 0) return (ui->chop_black < 11u) ? 2u : 0u;
        return 0u;
    }

    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    const md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
    uint8_t tlen = pt->track_len[trk] ? pt->track_len[trk] : 8u;

    /* 16 white keys = 16-step sequencer LEDs */
    int wi = key_to_white_idx(raw_key);
    if (wi >= 0) {
        uint8_t sidx = (uint8_t)((ui->step_page & 1u) * 16u + (uint8_t)wi);
        if (sidx >= tlen) return 0u;
        uint8_t play_step = eng->seq.running
            ? (uint8_t)((eng->seq.count > 0u ? (eng->seq.count - 1u) : 0u) % tlen)
            : 255u;
        if (sidx == play_step) return 3u;
        return md_step_vel(pt->grid[trk][sidx]) ? 2u : 0u;
    }

    /* 8 black instrument keys (OP1..GLO): selected=3, sounding=2, unmuted=1, muted=0 */
    int inst = key_to_inst_idx(raw_key);
    if (inst >= 0) {
        uint8_t itrk = k_inst_tracks[inst];
        bool muted = (eng->project.mute_mask & (1u << itrk)) != 0u;
        if (ui->page_mute_held) {
            return muted ? 0u : 3u; /* Hold-mute view: lit = audible, dark = muted */
        }
        if (itrk == trk) return muted ? 1u : 3u;
        if (muted) return 0u;
        return (eng->mixer.peak[itrk] > 0.08f) ? 2u : 1u;
    }

    /* MONO / POLY loop-length LEDs */
    if (raw_key == MD_KEY_MONO) return (pt->steps > 4u) ? 1u : 0u;
    if (raw_key == MD_KEY_POLY) return (pt->steps < 32u) ? 1u : 0u;

    /* Last black key (PAGE 17-32 / HOLD MUTE) */
    if (raw_key == MD_KEY_PAGE_MUTE) {
        if (ui->page_mute_held) return 3u;
        if (pt->steps > 16u) return (ui->step_page & 1u) ? 3u : 1u;
        return 0u;
    }
    return 0u;
}

static void sync_part_steps(md_part_t *pt)
{
    uint8_t max_len = 1u;
    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
        uint8_t l = pt->track_len[i];
        if (l < 1u) l = 1u;
        if (l > MD_MAX_STEPS) l = MD_MAX_STEPS;
        if (l > max_len) max_len = l;
    }
    pt->steps = max_len;
}

static bool any_hold_active(const md_ui_t *ui)
{
    return ui->rec_held || ui->glo_held || ui->home_held || ui->seq_held || ui->arp_held
        || ui->oct_minus_held || ui->oct_plus_held || ui->page_mute_held;
}

/* ---------- Seeded Role-Aware Randomizer & Controlled Pattern Variation ---------- */

static uint32_t ui_next_seed(md_ui_t *ui, const md_engine_t *eng)
{
    ui->rand_nonce++;
    uint32_t s = 0x9E3779B9u
               ^ (ui->rand_nonce * 0x85EBCA6Bu)
               ^ (ui->anim_frame * 0xC2B2AE35u)
               ^ (eng->seq.count * 0x27D4EB2Fu)
               ^ ((uint32_t)ui->selected_track << 24)
               ^ ((uint32_t)eng->project.active_pattern << 16);
    if (s == 0u) s = 0x6D2B79F5u;
    s ^= s >> 16;
    s *= 0x7FEB352Du;
    s ^= s >> 15;
    s *= 0x846CA68Bu;
    s ^= s >> 16;
    return s ? s : 0xA5A55A5Au;
}

static uint32_t prng_next(uint32_t *st)
{
    uint32_t x = *st;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *st = x;
    return x;
}

static uint32_t prng_pct(uint32_t *st)
{
    return prng_next(st) % 100u;
}

static uint32_t scale_prob(uint32_t base_pct, uint8_t dens)
{
    uint32_t v = (base_pct * (uint32_t)dens) / 65u;
    return (v > 98u) ? 98u : v;
}

static void fill_random_track_once(md_part_t *pt, uint8_t trk, uint8_t dens, uint32_t *rng)
{
    uint8_t tlen = pt->track_len[trk];
    if (tlen < 1u || tlen > MD_MAX_STEPS) tlen = 16u;
    memset(pt->grid[trk], 0, sizeof(pt->grid[trk]));

    uint32_t style = prng_next(rng) % 3u;
    uint32_t hits = 0u;

    for (uint8_t s = 0u; s < tlen; ++s) {
        uint8_t m = (uint8_t)(s % 16u);
        uint32_t p = 0u;
        uint8_t vel = 96u;
        uint8_t flags = 0u;
        uint8_t ratch = 1u;
        uint8_t prob = 100u;

        switch (trk) {
        case MD_TRK_BD:
            if (m == 0u) {
                p = (s == 0u) ? 96u : scale_prob(88u, dens);
                vel = 124u;
                flags = MD_STEP_ACCENT;
            } else if (style == 0u) {
                /* Four-on-the-floor + occasional pickup */
                if (m == 4u || m == 8u || m == 12u) {
                    p = scale_prob(86u, dens);
                    vel = (uint8_t)(114u + (prng_next(rng) % 14u));
                    if (m == 8u && prng_pct(rng) < 55u) flags |= MD_STEP_ACCENT;
                } else if (m == 10u || m == 14u) {
                    p = scale_prob(24u, dens);
                    vel = (uint8_t)(82u + (prng_next(rng) % 24u));
                } else {
                    p = scale_prob(7u, dens);
                    vel = (uint8_t)(72u + (prng_next(rng) % 24u));
                }
            } else if (style == 1u) {
                /* Syncopated electro */
                if (m == 6u || m == 10u) {
                    p = scale_prob(76u, dens);
                    vel = (uint8_t)(108u + (prng_next(rng) % 18u));
                    if (prng_pct(rng) < 40u) flags |= MD_STEP_ACCENT;
                } else if (m == 3u || m == 14u) {
                    p = scale_prob(34u, dens);
                    vel = (uint8_t)(84u + (prng_next(rng) % 22u));
                } else {
                    p = scale_prob(9u, dens);
                    vel = (uint8_t)(74u + (prng_next(rng) % 22u));
                }
            } else {
                /* Broken / boom-bap */
                if (m == 10u) {
                    p = scale_prob(82u, dens);
                    vel = 118u;
                    flags |= MD_STEP_ACCENT;
                } else if (m == 3u || m == 7u || m == 8u || m == 13u) {
                    p = scale_prob(36u, dens);
                    vel = (uint8_t)(80u + (prng_next(rng) % 26u));
                } else {
                    p = scale_prob(8u, dens);
                    vel = (uint8_t)(72u + (prng_next(rng) % 22u));
                }
            }
            break;

        case MD_TRK_SD:
            if (m == 4u || m == 12u) {
                p = scale_prob(88u, dens);
                vel = (uint8_t)(112u + (prng_next(rng) % 16u));
                if (prng_pct(rng) < 60u) flags |= MD_STEP_ACCENT;
                if (prng_pct(rng) < 18u) flags |= MD_STEP_FLAM;
                if (prng_pct(rng) < 35u) flags |= MD_STEP_SEND_REV;
            } else if (m == 7u || m == 9u || m == 14u || m == 15u) {
                p = scale_prob(28u, dens);
                vel = (uint8_t)(54u + (prng_next(rng) % 28u));
                if ((m == 14u || m == 15u) && prng_pct(rng) < 22u) ratch = 2u;
                if (prng_pct(rng) < 25u) prob = 80u;
            } else {
                p = scale_prob(7u, dens);
                vel = (uint8_t)(52u + (prng_next(rng) % 24u));
            }
            break;

        case MD_TRK_CH:
            if ((m & 1u) == 0u) {
                p = scale_prob(style == 1u ? 88u : 72u, dens);
                vel = (uint8_t)((m == 2u || m == 6u || m == 10u || m == 14u)
                                ? (88u + (prng_next(rng) % 24u))
                                : (66u + (prng_next(rng) % 22u)));
                if ((m & 3u) == 2u && prng_pct(rng) < 30u) flags |= MD_STEP_ACCENT;
            } else {
                p = scale_prob(style == 1u ? 66u : 34u, dens);
                vel = (uint8_t)(52u + (prng_next(rng) % 30u));
            }
            if ((m == 7u || m == 14u || m == 15u || prng_pct(rng) < 8u) && prng_pct(rng) < 26u) {
                ratch = (prng_pct(rng) < 72u) ? 2u : 4u;
            }
            break;

        case MD_TRK_OH:
            if (m == 2u || m == 6u || m == 10u || m == 14u) {
                p = scale_prob((m == 14u) ? 66u : 48u, dens);
                vel = (uint8_t)(88u + (prng_next(rng) % 28u));
                if (prng_pct(rng) < 35u) flags |= MD_STEP_ACCENT;
            } else {
                p = scale_prob(7u, dens);
                vel = (uint8_t)(72u + (prng_next(rng) % 24u));
            }
            break;

        case MD_TRK_LT:
        case MD_TRK_MT:
        case MD_TRK_HT: {
            bool pref = (trk == MD_TRK_HT && (m == 2u || m == 10u || m == 11u))
                     || (trk == MD_TRK_MT && (m == 6u || m == 12u || m == 13u))
                     || (trk == MD_TRK_LT && (m == 8u || m == 14u || m == 15u));
            if (pref) {
                p = scale_prob(46u, dens);
                vel = (uint8_t)(86u + (prng_next(rng) % 30u));
                if (m >= 12u && prng_pct(rng) < 18u) flags |= MD_STEP_FLAM;
            } else if (m >= 11u) {
                p = scale_prob(24u, dens);
                vel = (uint8_t)(76u + (prng_next(rng) % 26u));
            } else {
                p = scale_prob(9u, dens);
                vel = (uint8_t)(68u + (prng_next(rng) % 24u));
            }
            break;
        }

        case MD_TRK_RS:
            if (m == 0u || m == 3u || m == 6u || m == 10u || m == 12u || m == 14u) {
                p = scale_prob(40u, dens);
                vel = (uint8_t)(82u + (prng_next(rng) % 30u));
                if (prng_pct(rng) < 40u) flags |= MD_STEP_SEND_DLY;
            } else {
                p = scale_prob(8u, dens);
                vel = (uint8_t)(68u + (prng_next(rng) % 22u));
            }
            break;

        case MD_TRK_CP:
            if (m == 4u || m == 12u) {
                p = scale_prob(72u, dens);
                vel = (uint8_t)(96u + (prng_next(rng) % 24u));
                if (prng_pct(rng) < 50u) flags |= MD_STEP_SEND_REV;
            } else if (m == 7u || m == 11u || m == 14u || m == 15u) {
                p = scale_prob(22u, dens);
                vel = (uint8_t)(64u + (prng_next(rng) % 26u));
            } else {
                p = scale_prob(6u, dens);
                vel = (uint8_t)(64u + (prng_next(rng) % 20u));
            }
            break;

        case MD_TRK_CB:
            if (m == 0u || m == 2u || m == 5u || m == 8u || m == 10u || m == 14u) {
                p = scale_prob(42u, dens);
                vel = (uint8_t)(80u + (prng_next(rng) % 28u));
                if (prng_pct(rng) < 30u) flags |= MD_STEP_SEND_DLY;
            } else {
                p = scale_prob(8u, dens);
                vel = (uint8_t)(68u + (prng_next(rng) % 22u));
            }
            break;

        case MD_TRK_CY:
        default:
            if (s == 0u) {
                p = scale_prob(58u, dens);
                vel = (uint8_t)(92u + (prng_next(rng) % 24u));
                flags |= MD_STEP_SEND_REV;
            } else if (style != 0u && (m == 2u || m == 6u || m == 10u || m == 14u)) {
                p = scale_prob(38u, dens);
                vel = (uint8_t)(66u + (prng_next(rng) % 24u));
            } else if (m == 8u) {
                p = scale_prob(24u, dens);
                vel = (uint8_t)(76u + (prng_next(rng) % 22u));
            } else {
                p = scale_prob(5u, dens);
                vel = (uint8_t)(64u + (prng_next(rng) % 20u));
            }
            break;
        }

        if (prng_pct(rng) < p) {
            pt->grid[trk][s] = md_make_step(vel, flags, ratch, prob, 0u);
            hits++;
        }
    }

    /* Ensure at least one musical hit on the track */
    if (hits == 0u) {
        uint8_t pos = (trk == MD_TRK_SD || trk == MD_TRK_CP)
                      ? (uint8_t)(4u % tlen)
                      : ((trk == MD_TRK_OH) ? (uint8_t)(2u % tlen) : 0u);
        pt->grid[trk][pos] = md_make_step(112u, MD_STEP_ACCENT, 1u, 100u, 0u);
    }
}

static void generate_random_track(md_ui_t *ui, md_engine_t *eng)
{
    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
    uint8_t dens = ui->rand_density_pct;
    if (dens < 10u) dens = 10u;
    if (dens > 100u) dens = 100u;

    md_step_t prev[MD_MAX_STEPS];
    memcpy(prev, pt->grid[trk], sizeof(prev));

    for (unsigned attempt = 0u; attempt < 4u; ++attempt) {
        uint32_t rng = ui_next_seed(ui, eng);
        fill_random_track_once(pt, trk, dens, &rng);
        if (memcmp(prev, pt->grid[trk], sizeof(prev)) != 0) break;
    }
    ui->needs_full_redraw = true;
}

static void generate_pattern_variation(md_ui_t *ui, md_engine_t *eng)
{
    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint32_t rng = ui_next_seed(ui, eng);
    uint32_t mutations = 0u;

    for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
        uint8_t tlen = pt->track_len[t];
        if (tlen < 1u || tlen > MD_MAX_STEPS) tlen = 16u;

        uint8_t orig_active = 0u;
        for (uint8_t s = 0u; s < tlen; ++s) {
            if (md_step_vel(pt->grid[t][s]) > 0u) orig_active++;
        }

        if (orig_active == 0u) {
            /* Lightly sprinkle 1..2 subtle fill/accent hits on ~25% of empty tracks */
            if (prng_pct(&rng) < 25u) {
                uint8_t n = (uint8_t)(1u + (prng_next(&rng) % 2u));
                for (uint8_t k = 0u; k < n; ++k) {
                    uint8_t pos = (uint8_t)(prng_next(&rng) % tlen);
                    uint8_t vel = (uint8_t)(64u + (prng_next(&rng) % 34u));
                    uint8_t fl = (t == MD_TRK_RS || t == MD_TRK_CB) ? MD_STEP_SEND_DLY : 0u;
                    pt->grid[t][pos] = md_make_step(vel, fl, 1u, 90u, 0u);
                    mutations++;
                }
            }
            continue;
        }

        md_step_t src[MD_MAX_STEPS];
        memcpy(src, pt->grid[t], sizeof(src));

        for (uint8_t s = 0u; s < tlen; ++s) {
            md_step_t st = src[s];
            uint8_t vel = md_step_vel(st);
            uint8_t m = (uint8_t)(s % 16u);
            bool anchor = (t == MD_TRK_BD && m == 0u)
                       || ((t == MD_TRK_SD || t == MD_TRK_CP) && (m == 4u || m == 12u));

            if (vel > 0u) {
                uint32_t roll = prng_pct(&rng);
                if (anchor) {
                    /* Preserve backbone anchors; only occasional articulation spice */
                    if (roll < 15u) {
                        uint8_t fl = (uint8_t)(st.vel_flags & 0xF0u);
                        if (t == MD_TRK_SD && prng_pct(&rng) < 50u) fl ^= MD_STEP_FLAM;
                        else fl ^= MD_STEP_ACCENT;
                        pt->grid[t][s] = md_make_step(vel, fl, md_step_ratchet(st), md_step_prob(st), md_step_cond(st));
                        mutations++;
                    }
                } else if (roll < 14u) {
                    /* Shift hit by +/-1 into an empty neighbor or drop it */
                    int dir = (prng_next(&rng) & 1u) ? 1 : -1;
                    uint8_t dst = (uint8_t)(((int)s + dir + (int)tlen) % (int)tlen);
                    if (md_step_vel(pt->grid[t][dst]) == 0u) {
                        pt->grid[t][dst] = st;
                        pt->grid[t][s] = md_make_step(0u, 0u, 1u, 100u, 0u);
                    } else {
                        pt->grid[t][s] = md_make_step(0u, 0u, 1u, 100u, 0u);
                    }
                    mutations++;
                } else if (roll < 30u) {
                    /* Tweak velocity, accent, flam, ratchet, or probability */
                    uint8_t fl = (uint8_t)(st.vel_flags & 0xF0u);
                    uint8_t r = md_step_ratchet(st);
                    uint8_t pr = md_step_prob(st);
                    int nv = (int)vel + ((prng_next(&rng) & 1u) ? 16 : -16);
                    if (nv < 40) nv = 40;
                    if (nv > 127) nv = 127;
                    uint32_t kind = prng_next(&rng) % 4u;
                    if (kind == 0u) fl ^= MD_STEP_ACCENT;
                    else if (kind == 1u && (t == MD_TRK_SD || t == MD_TRK_LT || t == MD_TRK_MT || t == MD_TRK_HT)) fl ^= MD_STEP_FLAM;
                    else if (kind == 2u && (t == MD_TRK_CH || t == MD_TRK_SD)) r = (r == 1u) ? 2u : 1u;
                    else pr = (pr == 100u) ? 80u : 100u;
                    pt->grid[t][s] = md_make_step((uint8_t)nv, fl, r, pr, md_step_cond(st));
                    mutations++;
                }
            } else {
                /* Rest step on an active track: ~10% chance to add a ghost/syncopated hit */
                if (prng_pct(&rng) < 10u && md_step_vel(pt->grid[t][s]) == 0u) {
                    uint8_t gvel = (uint8_t)(52u + (prng_next(&rng) % 36u));
                    uint8_t r = (t == MD_TRK_CH && prng_pct(&rng) < 20u) ? 2u : 1u;
                    uint8_t pr = (prng_pct(&rng) < 35u) ? 80u : 100u;
                    pt->grid[t][s] = md_make_step(gvel, 0u, r, pr, 0u);
                    mutations++;
                }
            }
        }
    }

    /* Guarantee visible variation even on very sparse patterns */
    if (mutations < 2u) {
        uint8_t trk = (uint8_t)(prng_next(&rng) % MD_NUM_TRACKS);
        uint8_t tlen = pt->track_len[trk] ? pt->track_len[trk] : 16u;
        uint8_t p1 = (uint8_t)(prng_next(&rng) % tlen);
        uint8_t p2 = (uint8_t)((p1 + 3u) % tlen);
        pt->grid[trk][p1] = md_make_step(88u, MD_STEP_ACCENT, 1u, 100u, 0u);
        pt->grid[trk][p2] = md_make_step(72u, 0u, 2u, 90u, 0u);
    }
    ui->needs_full_redraw = true;
}

static void generate_full_kit_beat(md_ui_t *ui, md_engine_t *eng)
{
    uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
    md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
    uint8_t dens = ui->rand_density_pct;
    if (dens < 10u) dens = 10u;
    if (dens > 100u) dens = 100u;

    uint32_t rng = ui_next_seed(ui, eng);
    /* Generate fresh musical grooves across all 8 core kit instruments */
    for (int ii = 0; ii < 8; ++ii) {
        uint8_t trk = k_inst_tracks[ii];
        fill_random_track_once(pt, trk, dens, &rng);
    }
    /* Keep toms clean so the 8-instrument kit groove punches clearly */
    memset(pt->grid[MD_TRK_LT], 0, sizeof(pt->grid[MD_TRK_LT]));
    memset(pt->grid[MD_TRK_MT], 0, sizeof(pt->grid[MD_TRK_MT]));
    memset(pt->grid[MD_TRK_HT], 0, sizeof(pt->grid[MD_TRK_HT]));

    if (eng->seq.automix.active && eng->seq.automix.has_snapshot &&
        pat == eng->seq.automix.saved_pat_idx && ui->edit_part == 0u) {
        eng->seq.automix.orig_part_a = *pt;
    }
    ui->needs_full_redraw = true;
}

/* ---------- Lifecycle & Tick / Service ---------- */

void md_ui_init(md_ui_t *ui, uint16_t *fb)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    md_gfx_init(&ui->gfx, fb);
    ui->page = MD_PAGE_SPLASH;
    ui->prev_page = MD_PAGE_STEPS;
    ui->selected_track = MD_TRK_BD;
    ui->len_preset_idx = 1u; /* 8 steps default (MONO->4, POLY->16->32) */
    ui->rand_density_pct = 65u;
    ui->last_play_step = 255u;
    ui->chop_white = 255u;
    ui->chop_black = 255u;
    ui->needs_full_redraw = true;
}

void md_ui_set_page(md_ui_t *ui, md_ui_page_t page)
{
    if (!ui || page >= MD_PAGE_COUNT) return;
    ui->idle_ms = 0u;
    if (ui->page != page) {
        ui->page = page;
        ui->last_play_step = 255u;
        memset(ui->last_meter_px, 0, sizeof(ui->last_meter_px));
        ui->needs_full_redraw = true;
    }
}

void md_ui_toast(md_ui_t *ui, const char *msg)
{
    if (!ui || !msg) return;
    snprintf(ui->toast_msg, sizeof(ui->toast_msg), "%s", msg);
    ui->toast_ms = 2200u;
    ui->needs_full_redraw = true;
}

void md_ui_tick(md_ui_t *ui, uint32_t dt_ms)
{
    if (!ui) return;
    ui->anim_frame++;
    if ((ui->anim_frame & 1u) == 0u) ui->anim_dirty = true;
    if (ui->toast_ms > 0u) {
        if (dt_ms >= ui->toast_ms) { ui->toast_ms = 0u; ui->needs_full_redraw = true; }
        else ui->toast_ms -= dt_ms;
    }
    if (any_hold_active(ui)) {
        ui->idle_ms = 0u;
        return;
    }
    if (ui->page == MD_PAGE_SPLASH || ui->page == MD_PAGE_SCREENSAVER || ui->page == MD_PAGE_LIVE) return;
    ui->idle_ms += dt_ms;
    if (ui->idle_ms >= MD_SCREENSAVER_TIMEOUT_MS) {
        ui->prev_page = ui->page;
        ui->page = MD_PAGE_SCREENSAVER;
        ui->needs_full_redraw = true;
    }
}

void md_ui_service(md_ui_t *ui, md_engine_t *eng, uint32_t dt_ms)
{
    if (!ui) return;
    md_ui_tick(ui, dt_ms);
    if (!eng) return;

    md_hold_action_t cur_act = MD_HOLD_NONE;
    uint32_t cur_ms = 0u;
    uint32_t cur_thr = MD_UI_HOLD_MS;

    if (ui->rec_held && !ui->rec_hold_fired) {
        ui->rec_hold_ms += dt_ms;
        if (ui->rec_hold_ms >= MD_UI_HOLD_MS) {
            ui->rec_hold_ms = MD_UI_HOLD_MS;
            ui->rec_hold_fired = true;
            for (uint8_t g = 0u; g < MD_CHOP_NUM_GROUPS; ++g) {
                eng->project.chop_mix[g] = 100u;
            }
            ui->active_hold = MD_HOLD_NONE;
            ui->hold_pct = 0u;
            ui->hold_overlay_visible = false;
            md_ui_set_page(ui, MD_PAGE_CHOP);
            md_ui_toast(ui, "ALL CHOP MIX: 100%!");
            return;
        }
        if (ui->rec_hold_ms >= 180u) {
            cur_act = MD_HOLD_CHOP_ALL_100;
            cur_ms = ui->rec_hold_ms;
            cur_thr = MD_UI_HOLD_MS;
        }
    }

    if (ui->glo_held && !ui->glo_hold_fired) {
        ui->glo_hold_ms += dt_ms;
        if (ui->glo_hold_ms >= MD_UI_HOLD_MS) {
            ui->glo_hold_ms = MD_UI_HOLD_MS;
            ui->glo_hold_fired = true;
            md_engine_save_undo(eng, ui->edit_part);
            generate_full_kit_beat(ui, eng);
            ui->active_hold = MD_HOLD_NONE;
            ui->hold_pct = 0u;
            ui->hold_overlay_visible = false;
            md_ui_toast(ui, "NEW FULL KIT BEAT!");
            return;
        }
        if (cur_act == MD_HOLD_NONE && ui->glo_hold_ms >= 180u) {
            cur_act = MD_HOLD_NEW_FULL_BEAT;
            cur_ms = ui->glo_hold_ms;
            cur_thr = MD_UI_HOLD_MS;
        }
    }

    if (ui->home_held && !ui->home_hold_fired) {
        const uint32_t home_thr = 500u;
        ui->home_hold_ms += dt_ms;
        if (ui->home_hold_ms >= home_thr) {
            ui->home_hold_ms = home_thr;
            ui->home_hold_fired = true;
            ui->active_hold = MD_HOLD_NONE;
            ui->hold_pct = 0u;
            ui->hold_overlay_visible = false;
            clear_chop_keys(ui, eng);
            md_ui_set_page(ui, MD_PAGE_MAIN);
            return;
        }
        if (cur_act == MD_HOLD_NONE && ui->home_hold_ms >= 180u) {
            cur_act = MD_HOLD_OPEN_MAIN;
            cur_ms = ui->home_hold_ms;
            cur_thr = home_thr;
        }
    }

    if (ui->seq_held && !ui->seq_hold_fired) {
        ui->seq_hold_ms += dt_ms;
        if (ui->seq_hold_ms >= MD_UI_HOLD_MS) {
            ui->seq_hold_ms = MD_UI_HOLD_MS;
            ui->seq_hold_fired = true;
            md_engine_save_undo(eng, ui->edit_part);
            generate_random_track(ui, eng);
            ui->active_hold = MD_HOLD_NONE;
            ui->hold_pct = 0u;
            ui->hold_overlay_visible = false;
            md_ui_toast(ui, "NEW RANDOM TRACK");
            return;
        }
        if (cur_act == MD_HOLD_NONE && ui->seq_hold_ms >= 180u) {
            cur_act = MD_HOLD_RANDOM_TRACK;
            cur_ms = ui->seq_hold_ms;
            cur_thr = MD_UI_HOLD_MS;
        }
    }

    if (ui->arp_held && !ui->arp_hold_fired) {
        ui->arp_hold_ms += dt_ms;
        if (ui->arp_hold_ms >= MD_UI_HOLD_MS) {
            ui->arp_hold_ms = MD_UI_HOLD_MS;
            ui->arp_hold_fired = true;
            md_engine_save_undo(eng, ui->edit_part);
            generate_pattern_variation(ui, eng);
            ui->active_hold = MD_HOLD_NONE;
            ui->hold_pct = 0u;
            ui->hold_overlay_visible = false;
            md_ui_toast(ui, "PATTERN VARIATION");
            return;
        }
        if (cur_act == MD_HOLD_NONE && ui->arp_hold_ms >= 180u) {
            cur_act = MD_HOLD_PATTERN_VAR;
            cur_ms = ui->arp_hold_ms;
            cur_thr = MD_UI_HOLD_MS;
        }
    }

    if (cur_act != MD_HOLD_NONE) {
        uint32_t span = (cur_thr > 180u) ? (cur_thr - 180u) : 1u;
        uint32_t pct = ((cur_ms - 180u) * 100u) / span;
        if (pct > 100u) pct = 100u;
        ui->active_hold = cur_act;
        ui->hold_pct = (uint8_t)pct;
        ui->hold_overlay_visible = true;
        ui->anim_dirty = true;
    } else if (ui->hold_overlay_visible) {
        ui->active_hold = MD_HOLD_NONE;
        ui->hold_pct = 0u;
        ui->hold_overlay_visible = false;
        ui->needs_full_redraw = true;
    }
}

static bool wake_if_saver(md_ui_t *ui)
{
    ui->idle_ms = 0u;
    if (ui->page == MD_PAGE_SCREENSAVER) {
        ui->page = (ui->prev_page > MD_PAGE_SPLASH && ui->prev_page < MD_PAGE_SCREENSAVER)
                   ? ui->prev_page : MD_PAGE_STEPS;
        ui->needs_full_redraw = true;
        return true;
    }
    return false;
}

uint8_t md_ui_live_led(const md_ui_t *ui, unsigned raw_key)
{
    for (unsigned g = 0u; g < 4u; ++g) {
        if (raw_key == k_live_mute_keys[g]) return (ui->live_mute & (1u << g)) ? 3u : 1u;
        if (raw_key == k_live_solo_keys[g]) return (ui->live_solo & (1u << g)) ? 3u : 1u;
    }
    return 0u;
}

/* ---------- Input Handlers ---------- */

void md_ui_on_key(md_ui_t *ui, md_engine_t *eng, uint16_t key_id, bool down)
{
    if (!ui || !eng || key_id >= 27u) return;

    /* Smart Hybrid 27-Key Live CHOP Performance Engine on CHOP_FX, MIXER, FX, and LIVE pages! */
    if (is_chop_page(ui->page)) {
        if (down && wake_if_saver(ui)) return;
        ui->idle_ms = 0u;
        if (down) ui->chop_key_mask |= (1u << key_id);
        else      ui->chop_key_mask &= ~(1u << key_id);

        int8_t wi = md_chop_key_to_white(key_id);
        int8_t bi = md_chop_key_to_black(key_id);
        if (down) {
            if (wi >= 0) ui->chop_white = (uint8_t)wi;
            if (bi >= 0) ui->chop_black = (uint8_t)bi;
        } else {
            if (wi >= 0 && ui->chop_white == (uint8_t)wi) {
                ui->chop_white = 255u;
                for (uint16_t k = 0u; k < 27u; ++k) {
                    if ((ui->chop_key_mask & (1u << k)) && md_chop_key_to_white(k) >= 0) {
                        ui->chop_white = (uint8_t)md_chop_key_to_white(k);
                    }
                }
            }
            if (bi >= 0 && ui->chop_black == (uint8_t)bi) {
                ui->chop_black = 255u;
                for (uint16_t k = 0u; k < 27u; ++k) {
                    if ((ui->chop_key_mask & (1u << k)) && md_chop_key_to_black(k) >= 0) {
                        ui->chop_black = (uint8_t)md_chop_key_to_black(k);
                    }
                }
            }
        }
        (void)md_engine_post_chop_keys(eng, ui->chop_key_mask, ui->chop_white, ui->chop_black);
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MD_PAGE_PERF) {
        if (key_id < 4u) {
            static const uint8_t k_divs[4] = { 1u, 2u, 4u, 8u };
            md_cmd_t c = { .type = MD_CMD_NOTE_REPEAT_SET,
                           .uval = ((down ? 1u : 0u) << 16) | ((uint32_t)k_divs[key_id] << 8) | ui->selected_track };
            md_engine_post_cmd(eng, &c);
            ui->needs_full_redraw = true;
            return;
        }
        if (key_id >= 4u && key_id < 8u) {
            static const uint8_t k_lens[4] = { 1u, 2u, 4u, 8u };
            md_cmd_t c = { .type = MD_CMD_STEP_REPEAT_SET,
                           .uval = ((down ? 1u : 0u) << 8) | k_lens[key_id - 4u] };
            md_engine_post_cmd(eng, &c);
            ui->needs_full_redraw = true;
            return;
        }
        if (key_id == 8u) {
            md_cmd_t c = { .type = MD_CMD_SCATTER_SET, .uval = down ? 1u : 0u };
            md_engine_post_cmd(eng, &c);
            ui->needs_full_redraw = true;
            return;
        }
        if (key_id == 9u) {
            md_cmd_t c = { .type = MD_CMD_FILL_SET, .uval = down ? 1u : 0u };
            md_engine_post_cmd(eng, &c);
            ui->needs_full_redraw = true;
            return;
        }
        if (down && key_id == 10u) {
            md_cmd_t c = { .type = MD_CMD_QUANTIZED_RESUME };
            md_engine_post_cmd(eng, &c);
            md_ui_toast(ui, "QUANT RESUME ARMED");
            return;
        }
        if (down && key_id == 11u) {
            if (md_engine_apply_recall(eng)) md_ui_toast(ui, "PATTERN RECALLED");
            return;
        }
    }

    /* Last black key (key 25): HOLD + OP1..GLO toggles track MUTE; TAP toggles page 1-16 <-> 17-32 (when len > 16) */
    if (key_id == MD_KEY_PAGE_MUTE) {
        if (down) {
            if (wake_if_saver(ui)) return;
            if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }
            ui->page_mute_held = true;
            ui->page_mute_combo_used = false;
            ui->needs_full_redraw = true;
        } else {
            if (ui->page_mute_held && !ui->page_mute_combo_used) {
                uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
                const md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
                if (pt->steps > 16u) {
                    ui->step_page = (uint8_t)((ui->step_page & 1u) ^ 1u);
                    md_ui_toast(ui, ui->step_page ? "STEPS 17-32 (P2)" : "STEPS 1-16 (P1)");
                } else {
                    ui->step_page = 0u;
                    md_ui_toast(ui, "LEN <=16 (POLY->32)");
                }
            }
            ui->page_mute_held = false;
            ui->page_mute_combo_used = false;
            ui->needs_full_redraw = true;
        }
        return;
    }

    if (!down) return;
    if (wake_if_saver(ui)) return;
    if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }

    /* Top black keys OP1..OP6, PIT, GLO -> select instrument (or toggle MUTE if last black key is held) */
    int inst = key_to_inst_idx(key_id);
    if (inst >= 0) {
        uint8_t trk = k_inst_tracks[inst];
        if (ui->page_mute_held) {
            ui->page_mute_combo_used = true;
            eng->project.mute_mask ^= (uint16_t)(1u << trk);
            bool muted = (eng->project.mute_mask & (1u << trk)) != 0u;
            char tbuf[32];
            snprintf(tbuf, sizeof(tbuf), "%s: %s", muted ? "MUTE" : "UNMUTE", k_inst_names[inst]);
            md_ui_toast(ui, tbuf);
            return;
        }
        ui->selected_track = trk;
        if ((eng->project.mute_mask & (1u << trk)) == 0u) {
            md_cmd_t c = { .type = MD_CMD_HIT, .uval = ((uint32_t)trk << 16) | (115u << 8) };
            md_engine_post_cmd(eng, &c);
        }
        ui->needs_full_redraw = true;
        return;
    }

    /* MONO black key: loop length / 2 (min 4, default 8) */
    if (key_id == MD_KEY_MONO) {
        set_global_loop_len_pow2(ui, eng, false);
        return;
    }

    /* POLY black key: loop length * 2 (max 32, default 8) */
    if (key_id == MD_KEY_POLY) {
        set_global_loop_len_pow2(ui, eng, true);
        return;
    }

    /* Bottom 16 white keys: classic 16-step sequencer toggle on active page (1..16 or 17..32) */
    int wi = key_to_white_idx(key_id);
    if (wi >= 0) {
        uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
        md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
        uint8_t s = (uint8_t)((ui->step_page & 1u) * 16u + (uint8_t)wi);
        md_step_t *st = &pt->grid[ui->selected_track % MD_NUM_TRACKS][s];
        if (md_step_vel(*st) == 0u) *st = md_make_step(108u, 0u, 1u, 100u, 0u);
        else *st = md_make_step(0u, 0u, 1u, 100u, 0u);
        ui->selected_step = s;
        ui->needs_full_redraw = true;
    }
}

void md_ui_on_button(md_ui_t *ui, md_engine_t *eng, uint16_t btn_id, bool down)
{
    if (!ui || !eng) return;

    /* 12 REC (33): Tap toggles CHOP_FX <-> STEPS; Hold (circular ring) sets ALL 4 CHOP groups = 100%! */
    if (btn_id == 33u) {
        if (down) {
            if (wake_if_saver(ui)) return;
            if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }
            ui->rec_held = true;
            ui->rec_hold_ms = 0u;
            ui->rec_hold_fired = false;
            ui->needs_full_redraw = true;
        } else {
            if (ui->rec_held && !ui->rec_hold_fired) {
                if (ui->page == MD_PAGE_CHOP) {
                    clear_chop_keys(ui, eng);
                    md_ui_set_page(ui, MD_PAGE_STEPS);
                } else {
                    md_ui_set_page(ui, MD_PAGE_CHOP);
                }
            }
            ui->rec_held = false;
            ui->rec_hold_ms = 0u;
            ui->rec_hold_fired = false;
            ui->needs_full_redraw = true;
        }
        return;
    }

    /* 6 GLO (27): Tap toggles 16-bar Drum Auto-Mix ON/OFF; Hold (circular ring) generates NEW FULL KIT BEAT! */
    if (btn_id == 27u) {
        if (down) {
            if (wake_if_saver(ui)) return;
            if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }
            ui->glo_held = true;
            ui->glo_hold_ms = 0u;
            ui->glo_hold_fired = false;
            ui->needs_full_redraw = true;
        } else {
            if (ui->glo_held && !ui->glo_hold_fired) {
                bool next = (eng->project.auto_mix == 0u);
                md_automix_set_active(eng, next);
                md_ui_toast(ui, next ? "AUTO-MIX: ON" : "AUTO-MIX: OFF");
            }
            ui->glo_held = false;
            ui->glo_hold_ms = 0u;
            ui->glo_hold_fired = false;
            ui->needs_full_redraw = true;
        }
        return;
    }

    /* 7 HOME (28): Instant tap opens Global MIXER; Hold 500ms (circular ring) opens MAIN (BPM/SWING/STEPS/CAOS)! */
    if (btn_id == 28u) {
        if (down) {
            if (wake_if_saver(ui)) return;
            ui->home_held = true;
            ui->home_hold_ms = 0u;
            ui->home_hold_fired = false;
            ui->mixer_sends_mode = false;
            md_ui_set_page(ui, MD_PAGE_MIXER);
            ui->needs_full_redraw = true;
        } else {
            ui->home_held = false;
            ui->home_hold_ms = 0u;
            ui->home_hold_fired = false;
            ui->needs_full_redraw = true;
        }
        return;
    }

    /* OCT- (9) and OCT+ (3): combo clears ALL 11 tracks; short-press runs on RELEASE */
    if (btn_id == 9u || btn_id == 3u) {
        if (down) {
            if (wake_if_saver(ui)) return;
            if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }
            if (btn_id == 9u) ui->oct_minus_held = true;
            else ui->oct_plus_held = true;
            if (ui->oct_minus_held && ui->oct_plus_held && !ui->oct_combo_fired) {
                ui->oct_combo_fired = true;
                md_engine_save_undo(eng, ui->edit_part);
                uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
                md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
                md_part_clear(pt, 255u);
                md_ui_toast(ui, "PATTERN CLEARED");
            }
        } else {
            bool was_held = (btn_id == 9u) ? ui->oct_minus_held : ui->oct_plus_held;
            if (btn_id == 9u) ui->oct_minus_held = false;
            else ui->oct_plus_held = false;

            if (was_held && !ui->oct_combo_fired) {
                if (btn_id == 9u) {
                    if (ui->page == MD_PAGE_LIVE) {
                        ui->live_slot = (uint8_t)((ui->live_slot + 3u) & 3u);
                        ui->needs_full_redraw = true;
                    } else {
                        /* OCT- alters current track's pattern using curated drum recipes */
                        alter_current_track_pattern(ui, eng);
                    }
                } else {
                    if (ui->page == MD_PAGE_LIVE) {
                        ui->live_slot = (uint8_t)((ui->live_slot + 1u) & 3u);
                        ui->needs_full_redraw = true;
                    } else {
                        /* OCT+ creates a new curated recipe pattern on the current track */
                        apply_new_track_recipe(ui, eng);
                    }
                }
            }
            if (!ui->oct_minus_held && !ui->oct_plus_held) {
                ui->oct_combo_fired = false;
            }
        }
        return;
    }

    /* SEQ (31): hold 700ms -> new random track; short-press on RELEASE -> STEPS / cycle page 1..4 */
    if (btn_id == 31u) {
        if (down) {
            if (wake_if_saver(ui)) return;
            if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }
            ui->seq_held = true;
            ui->seq_hold_ms = 0u;
            ui->seq_hold_fired = false;
        } else {
            if (ui->seq_held && !ui->seq_hold_fired) {
                clear_chop_keys(ui, eng);
                if (ui->page == MD_PAGE_STEPS) ui->step_page = (uint8_t)((ui->step_page + 1u) & 3u);
                else md_ui_set_page(ui, MD_PAGE_STEPS);
            }
            ui->seq_held = false;
            ui->seq_hold_ms = 0u;
            ui->seq_hold_fired = false;
            ui->needs_full_redraw = true;
        }
        return;
    }

    /* ARP (30): hold 700ms -> pattern variation; short-press on RELEASE -> toggle EDIT A/B */
    if (btn_id == 30u) {
        if (down) {
            if (wake_if_saver(ui)) return;
            if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }
            ui->arp_held = true;
            ui->arp_hold_ms = 0u;
            ui->arp_hold_fired = false;
        } else {
            if (ui->arp_held && !ui->arp_hold_fired) {
                ui->edit_part ^= 1u;
                md_ui_toast(ui, ui->edit_part ? "EDIT PART B" : "EDIT PART A");
            }
            ui->arp_held = false;
            ui->arp_hold_ms = 0u;
            ui->arp_hold_fired = false;
            ui->needs_full_redraw = true;
        }
        return;
    }

    if (!down) return;
    if (wake_if_saver(ui)) return;
    if (ui->page == MD_PAGE_SPLASH) { md_ui_set_page(ui, MD_PAGE_STEPS); return; }

    switch (btn_id) {
    case 0: { /* PLAY / STOP */
        md_cmd_t c = { .type = eng->seq.running ? MD_CMD_STOP : MD_CMD_PLAY };
        md_engine_post_cmd(eng, &c);
        break;
    }
    case 22: /* 1 FX -> Open 5-Page Global FX (tap again cycles FX 1/5..5/5!) */
        if (ui->page == MD_PAGE_FX) {
            ui->fx_subpage = (uint8_t)((ui->fx_subpage + 1u) % 5u);
        } else {
            md_ui_set_page(ui, MD_PAGE_FX);
        }
        break;
    case 23: /* 2 SEL -> VOICE */
        clear_chop_keys(ui, eng);
        md_ui_set_page(ui, MD_PAGE_VOICE);
        break;
    case 24: /* 3 ENV -> toggle MIXER SENDS/PAN <-> MIXER VOL/MUTE/SOLO */
        if (ui->page == MD_PAGE_MIXER) {
            ui->mixer_sends_mode = !ui->mixer_sends_mode;
        } else {
            ui->mixer_sends_mode = true;
            md_ui_set_page(ui, MD_PAGE_MIXER);
        }
        break;
    case 25: /* 4 LFO -> cycle LENGTH <-> GLOBAL <-> LIVE */
        if (ui->page == MD_PAGE_LENGTH) {
            clear_chop_keys(ui, eng);
            md_ui_set_page(ui, MD_PAGE_GLOBAL);
        } else if (ui->page == MD_PAGE_GLOBAL) {
            md_ui_set_page(ui, MD_PAGE_LIVE);
        } else {
            clear_chop_keys(ui, eng);
            md_ui_set_page(ui, MD_PAGE_LENGTH);
        }
        break;
    case 26: /* 5 EDIT -> PERF */
        clear_chop_keys(ui, eng);
        md_ui_set_page(ui, MD_PAGE_PERF);
        break;
    case 29: /* 8 SAVE -> SONG */
        clear_chop_keys(ui, eng);
        md_ui_set_page(ui, MD_PAGE_SONG);
        break;
    default: break;
    }
    ui->needs_full_redraw = true;
}

void md_ui_on_encoder(md_ui_t *ui, md_engine_t *eng, uint16_t enc_id, int16_t delta)
{
    if (!ui || !eng || delta == 0) return;
    if (wake_if_saver(ui)) return;

    if (enc_id == 6u) {
        /* SELECT encoder: switches FX 1/5..5/5 on FX page, Global Tempo BPM everywhere else! */
        if (ui->page == MD_PAGE_FX) {
            int dir = (delta > 0) ? 1 : -1;
            ui->fx_subpage = (uint8_t)(((int)ui->fx_subpage + dir + 5) % 5);
            ui->needs_full_redraw = true;
            return;
        }
        int bpm = (int)eng->project.bpm + delta;
        eng->project.bpm = (uint16_t)(bpm < 40 ? 40 : (bpm > 240 ? 240 : bpm));
        md_engine_sync_params(eng);
        ui->needs_full_redraw = true;
        return;
    }
    if (enc_id == 4u) { /* ALGORITHM encoder = Global Groove (Swing 50..75%) from ANY page */
        int sw = (int)eng->project.swing + delta;
        eng->project.swing = (uint8_t)(sw < 50 ? 50 : (sw > 75 ? 75 : sw));
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MD_PAGE_CHOP && enc_id < 4u) {
        /* CHOP_FX Mixer: K1:KICK, K2:SD/CP, K3:HATS, K4:PERC (0..100%) */
        int v = (int)eng->project.chop_mix[enc_id] + delta * 4;
        eng->project.chop_mix[enc_id] = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MD_PAGE_MAIN && enc_id < 4u) {
        /* MAIN page: K1:BPM, K2:SWING, K3:LOOP STEPS, K4:CAOS */
        if (enc_id == 0u) {
            int bpm = (int)eng->project.bpm + delta * 2;
            eng->project.bpm = (uint16_t)(bpm < 40 ? 40 : (bpm > 240 ? 240 : bpm));
            md_engine_sync_params(eng);
        } else if (enc_id == 1u) {
            int sw = (int)eng->project.swing + delta;
            eng->project.swing = (uint8_t)(sw < 50 ? 50 : (sw > 75 ? 75 : sw));
        } else if (enc_id == 2u) {
            int idx = (int)ui->len_preset_idx + (delta > 0 ? 1 : -1);
            if (idx < 0) idx = 0;
            if (idx > 7) idx = 7;
            ui->len_preset_idx = (uint8_t)idx;
            uint8_t plen = k_len_presets[idx];
            uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
            md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
            for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) pt->track_len[i] = plen;
            pt->steps = plen;
            ui->step_page = 0u;
        } else {
            int ch = (int)eng->project.chaos + delta * 4;
            eng->project.chaos = (uint8_t)(ch < 0 ? 0 : (ch > 100 ? 100 : ch));
        }
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MD_PAGE_LIVE && enc_id < 4u) {
        uint16_t mask = eng->project.live_groups[enc_id];
        for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
            if (!(mask & (1u << i))) continue;
            if (ui->live_row == 0u) {
                int v = (int)eng->project.voices[i].level + delta * 3;
                eng->project.voices[i].level = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
            } else if (ui->live_row == 1u) {
                int v = (int)eng->project.voices[i].send_reverb + delta * 3;
                eng->project.voices[i].send_reverb = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
            } else if (ui->live_row == 2u) {
                eng->mixer.live_lpf[i] = md_clampf(eng->mixer.live_lpf[i] + (float)delta * 0.03f, 0.0f, 1.0f);
            } else if (ui->live_row == 3u) {
                eng->mixer.live_sat[i] = md_clampf(eng->mixer.live_sat[i] + (float)delta * 0.03f, 0.0f, 1.0f);
            } else {
                int v = (int)eng->project.voices[i].send_delay + delta * 3;
                eng->project.voices[i].send_delay = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
            }
        }
        ui->needs_full_redraw = true;
        return;
    }

    uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
    md_voice_params_t *vp = &eng->project.voices[trk];

    /* PRESETS encoder (enc_id 5): cycle curated presets for the selected instrument
     * (kept page-local on FX filter mode and MIXER sends toggle) */
    if (enc_id == 5u && ui->page != MD_PAGE_FX && ui->page != MD_PAGE_MIXER) {
        int inst = track_to_inst_idx(trk);
        if (inst >= 0) {
            int np = ((int)vp->preset_idx + (delta > 0 ? 1 : -1)) % (int)MD_PRESETS_PER_INST;
            if (np < 0) np += (int)MD_PRESETS_PER_INST;
            apply_inst_preset(eng, inst, (uint8_t)np);
            if ((eng->project.mute_mask & (1u << trk)) == 0u && !eng->seq.running) {
                md_cmd_t c = { .type = MD_CMD_HIT, .uval = ((uint32_t)trk << 16) | (115u << 8) };
                md_engine_post_cmd(eng, &c);
            }
            char tbuf[32];
            snprintf(tbuf, sizeof(tbuf), "%s: %s", k_inst_short[inst], k_inst_presets[inst][np].name);
            md_ui_toast(ui, tbuf);
            return;
        }
        vp->character = (uint8_t)((vp->character + (delta > 0 ? 1u : 2u)) % MD_CHAR_COUNT);
        ui->needs_full_redraw = true;
        return;
    }

    if (ui->page == MD_PAGE_STEPS || ui->page == MD_PAGE_VOICE) {
        /* Classic Drum Machine Knobs for selected instrument:
         * K1 = VOLUME, K2 = PITCH, K3 = DECAY, K4 = WARM / SATURATION */
        if (enc_id == 0u) {
            int lv = (int)vp->level + delta * 3;
            vp->level = (uint8_t)(lv < 0 ? 0 : (lv > 100 ? 100 : lv));
        } else if (enc_id == 1u) {
            int t = (int)vp->tune + delta;
            vp->tune = (int8_t)(t < -24 ? -24 : (t > 24 ? 24 : t));
        } else if (enc_id == 2u) {
            int d = (int)vp->decay + delta * 3;
            vp->decay = (uint8_t)(d < 0 ? 0 : (d > 100 ? 100 : d));
        } else if (enc_id == 3u) {
            int w = (int)vp->warm + delta * 4;
            vp->warm = (uint8_t)(w < 0 ? 0 : (w > 100 ? 100 : w));
        }
    } else if (ui->page == MD_PAGE_FX) {
        md_fx_params_t *fx = &eng->project.fx;
        int dir = (delta > 0) ? 1 : -1;
        if (enc_id == 5u) {
            fx->filter_mode = (uint8_t)((fx->filter_mode + (delta > 0 ? 1u : 2u)) % 3u);
        } else if (ui->fx_subpage == 0u) { /* FX 1/5: FILTER & WAVE */
            if (enc_id == 0u) { int c = (int)fx->filter_cutoff + delta * 3; fx->filter_cutoff = (uint8_t)(c < 0 ? 0 : (c > 100 ? 100 : c)); }
            else if (enc_id == 1u) { int r = (int)fx->filter_reso + delta * 3; fx->filter_reso = (uint8_t)(r < 0 ? 0 : (r > 85 ? 85 : r)); }
            else if (enc_id == 2u) { int a = (int)fx->wave_attack + delta * 4; fx->wave_attack = (int8_t)(a < -50 ? -50 : (a > 50 ? 50 : a)); }
            else if (enc_id == 3u) {
                int base = (fx->filter_mode == 0u) ? 0 : (int)fx->filter_mix;
                int m = base + delta * 4;
                if (m < 0) m = 0;
                if (m > 100) m = 100;
                fx->filter_mix = (uint8_t)m;
                if (m > 0 && fx->filter_mode == 0u) fx->filter_mode = 1u;
            }
        } else if (ui->fx_subpage == 1u) { /* FX 2/5: SATURATION / DRIVE */
            if (enc_id == 0u) { int d = (int)fx->master_drive + delta * 4; fx->master_drive = (uint8_t)(d < 0 ? 0 : (d > 100 ? 100 : d)); }
            else if (enc_id == 1u) { int s = (int)fx->wave_sustain + delta * 4; fx->wave_sustain = (int8_t)(s < -50 ? -50 : (s > 50 ? 50 : s)); }
            else if (enc_id == 2u) { int ac = (int)fx->accent_level + delta * 4; fx->accent_level = (uint8_t)(ac < 0 ? 0 : (ac > 100 ? 100 : ac)); }
            else if (enc_id == 3u) {
                int m = (int)fx->sat_mix + delta * 4;
                if (m < 0) m = 0;
                if (m > 100) m = 100;
                fx->sat_mix = (uint8_t)m;
                if (m > 0 && fx->master_drive == 0u) fx->master_drive = 30u;
            }
        } else if (ui->fx_subpage == 2u) { /* FX 3/5: TEMPO DELAY */
            if (enc_id == 0u) { fx->delay_div = (uint8_t)(((int)fx->delay_div + dir + 5) % 5); md_engine_sync_params(eng); }
            else if (enc_id == 1u) { int fb = (int)fx->delay_fb + delta * 4; fx->delay_fb = (uint8_t)(fb < 0 ? 0 : (fb > 90 ? 90 : fb)); }
            else if (enc_id == 2u) { fx->scatter_type = (uint8_t)(((int)fx->scatter_type + dir + 8) & 7); }
            else if (enc_id == 3u) { int m = (int)fx->delay_mix + delta * 4; fx->delay_mix = (uint8_t)(m < 0 ? 0 : (m > 100 ? 100 : m)); }
        } else if (ui->fx_subpage == 3u) { /* FX 4/5: FDN REVERB */
            if (enc_id == 0u) { int d = (int)fx->reverb_decay + delta * 4; fx->reverb_decay = (uint8_t)(d < 20 ? 20 : (d > 90 ? 90 : d)); }
            else if (enc_id == 1u) { int sd = (int)fx->scatter_depth + delta * 5; fx->scatter_depth = (uint8_t)(sd < 0 ? 0 : (sd > 100 ? 100 : sd)); }
            else if (enc_id == 2u) { int tr = (int)vp->send_reverb + delta * 4; vp->send_reverb = (uint8_t)(tr < 0 ? 0 : (tr > 100 ? 100 : tr)); }
            else if (enc_id == 3u) { int m = (int)fx->reverb_mix + delta * 4; fx->reverb_mix = (uint8_t)(m < 0 ? 0 : (m > 100 ? 100 : m)); }
        } else { /* FX 5/5: FX MINI-MIXER (0% = auto-bypass!) */
            if (enc_id == 0u) {
                int base = (fx->filter_mode == 0u) ? 0 : (int)fx->filter_mix;
                int m = base + delta * 4;
                if (m < 0) m = 0;
                if (m > 100) m = 100;
                fx->filter_mix = (uint8_t)m;
                if (m > 0 && fx->filter_mode == 0u) fx->filter_mode = 1u;
            } else if (enc_id == 1u) {
                int base = (fx->master_drive == 0u) ? 0 : (int)fx->sat_mix;
                int m = base + delta * 4;
                if (m < 0) m = 0;
                if (m > 100) m = 100;
                fx->sat_mix = (uint8_t)m;
                if (m > 0 && fx->master_drive == 0u) fx->master_drive = 30u;
            } else if (enc_id == 2u) {
                int m = (int)fx->delay_mix + delta * 4;
                fx->delay_mix = (uint8_t)(m < 0 ? 0 : (m > 100 ? 100 : m));
            } else if (enc_id == 3u) {
                int m = (int)fx->reverb_mix + delta * 4;
                fx->reverb_mix = (uint8_t)(m < 0 ? 0 : (m > 100 ? 100 : m));
            }
        }
    } else if (ui->page == MD_PAGE_PERF) {
        if (enc_id == 0u) eng->project.fx.scatter_type = (uint8_t)((eng->project.fx.scatter_type + (delta > 0 ? 1u : 7u)) & 7u);
        else if (enc_id == 1u) { int d = (int)eng->project.fx.scatter_depth + delta * 5; eng->project.fx.scatter_depth = (uint8_t)(d < 0 ? 0 : (d > 100 ? 100 : d)); }
        else if (enc_id == 2u) { int sw = (int)eng->project.swing + delta; eng->project.swing = (uint8_t)(sw < 50 ? 50 : (sw > 75 ? 75 : sw)); }
        else if (enc_id == 3u) {
            int dn = (int)ui->rand_density_pct + delta * 5;
            ui->rand_density_pct = (uint8_t)(dn < 10 ? 10 : (dn > 100 ? 100 : dn));
        }
    } else if (ui->page == MD_PAGE_MIXER) {
        if (enc_id == 0u) {
            int t = (int)ui->selected_track + delta;
            ui->selected_track = (uint8_t)(t < 0 ? 0 : (t >= (int)MD_NUM_TRACKS ? (int)(MD_NUM_TRACKS - 1u) : t));
        } else if (enc_id == 5u) {
            ui->mixer_sends_mode = !ui->mixer_sends_mode;
        } else if (!ui->mixer_sends_mode) {
            if (enc_id == 1u) {
                int l = (int)vp->level + delta * 3;
                vp->level = (uint8_t)(l < 0 ? 0 : (l > 100 ? 100 : l));
            } else if (enc_id == 2u) {
                if (delta > 0) eng->project.mute_mask |= (uint16_t)(1u << trk);
                else eng->project.mute_mask &= (uint16_t)~(1u << trk);
            } else if (enc_id == 3u) {
                if (delta > 0) eng->project.solo_mask |= (uint16_t)(1u << trk);
                else eng->project.solo_mask &= (uint16_t)~(1u << trk);
            }
        } else {
            if (enc_id == 1u) {
                int p = (int)vp->pan + delta * 4;
                vp->pan = (int8_t)(p < -50 ? -50 : (p > 50 ? 50 : p));
            } else if (enc_id == 2u) {
                int d = (int)vp->send_delay + delta * 4;
                vp->send_delay = (uint8_t)(d < 0 ? 0 : (d > 100 ? 100 : d));
            } else if (enc_id == 3u) {
                int r = (int)vp->send_reverb + delta * 4;
                vp->send_reverb = (uint8_t)(r < 0 ? 0 : (r > 100 ? 100 : r));
            }
        }
    } else if (ui->page == MD_PAGE_LENGTH) {
        uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
        md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
        if (enc_id == 0u) {
            int t = (int)ui->selected_track + delta;
            ui->selected_track = (uint8_t)(t < 0 ? 0 : (t >= (int)MD_NUM_TRACKS ? (int)(MD_NUM_TRACKS - 1u) : t));
        } else if (enc_id == 1u) {
            uint8_t cur = pt->track_len[trk];
            int idx;
            if (delta > 0) {
                idx = 7;
                for (int k = 0; k < 8; ++k) {
                    if (k_len_presets[k] > cur) { idx = k; break; }
                }
                idx += (delta - 1);
                if (idx > 7) idx = 7;
            } else {
                idx = 0;
                for (int k = 7; k >= 0; --k) {
                    if (k_len_presets[k] < cur) { idx = k; break; }
                }
                idx += (delta + 1);
                if (idx < 0) idx = 0;
            }
            ui->len_preset_idx = (uint8_t)idx;
            pt->track_len[trk] = k_len_presets[idx];
            sync_part_steps(pt);
        } else if (enc_id == 2u) {
            int l = (int)pt->track_len[trk] + delta;
            pt->track_len[trk] = (uint8_t)(l < 1 ? 1 : (l > (int)MD_MAX_STEPS ? (int)MD_MAX_STEPS : l));
            sync_part_steps(pt);
        } else if (enc_id == 3u) {
            int idx = (int)ui->len_preset_idx + delta;
            if (idx < 0) idx = 0;
            if (idx > 7) idx = 7;
            ui->len_preset_idx = (uint8_t)idx;
            uint8_t plen = k_len_presets[idx];
            for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) pt->track_len[i] = plen;
            pt->steps = plen;
        }
    } else if (ui->page == MD_PAGE_SONG) {
        if (enc_id == 0u) {
            eng->project.active_pattern = (uint8_t)(((int)eng->project.active_pattern + (delta > 0 ? 1 : -1)) & 7);
        } else if (enc_id == 1u) {
            eng->project.part_mode = (uint8_t)((eng->project.part_mode + (delta > 0 ? 1u : 2u)) % 3u);
        } else if (enc_id == 2u) {
            int sl = (int)eng->project.song_len + delta;
            eng->project.song_len = (uint8_t)(sl < 1 ? 1 : (sl > (int)MD_SONG_MAX_LEN ? (int)MD_SONG_MAX_LEN : sl));
        } else if (enc_id == 3u) {
            eng->project.song_mode = (delta > 0) ? 1u : 0u;
        }
    } else if (ui->page == MD_PAGE_GLOBAL) {
        if (enc_id == 0u) eng->project.midi_clock_mode = (uint8_t)((eng->project.midi_clock_mode + (delta > 0 ? 1u : 3u)) & 3u);
        else if (enc_id == 1u) eng->project.midi_channel = (uint8_t)((eng->project.midi_channel + (delta > 0 ? 1u : 15u)) & 15u);
        else if (enc_id == 2u) md_project_apply_kit(&eng->project, (uint8_t)((eng->project.active_kit + 1u) % MD_NUM_KITS));
    }
    ui->needs_full_redraw = true;
}

/* ---------- Drawing Helpers (Dirty-Rect Friendly) ---------- */

static void draw_header(md_ui_t *ui, const md_engine_t *eng)
{
    md_gfx_t *g = &ui->gfx;
    char hbuf[24];
    char fx_title[12];
    const char *title = (ui->page == MD_PAGE_MIXER && ui->mixer_sends_mode)
                        ? "MIX:SND" : k_pages[ui->page];
    if (ui->page == MD_PAGE_FX) {
        snprintf(fx_title, sizeof(fx_title), "FX %u/5", (unsigned)((ui->fx_subpage % 5u) + 1u));
        title = fx_title;
    }

    md_gfx_fill_rect(g, 0u, 0u, MD_UI_W, 23u, C_HDR);
    md_gfx_fill_rect(g, 0u, 23u, MD_UI_W, 2u, eng->project.auto_mix ? C_AMBER : C_ORANGE);
    md_gfx_draw_text(g, 4u, 8u, title, C_ORANGE, C_HDR, 1u);

    /* Global Tempo (SELECT knob) */
    snprintf(hbuf, sizeof(hbuf), "%3uBPM", (unsigned)eng->project.bpm);
    md_gfx_fill_rect(g, 52u, 4u, 44u, 15u, C_PANEL);
    md_gfx_draw_text(g, 56u, 8u, hbuf, C_CYAN, C_PANEL, 1u);

    /* Global Groove (ALGORITHM knob) */
    snprintf(hbuf, sizeof(hbuf), "G:%2u %s", (unsigned)eng->project.swing, groove_label(eng->project.swing));
    md_gfx_fill_rect(g, 100u, 4u, 60u, 15u, C_PANEL);
    md_gfx_draw_text(g, 103u, 8u, hbuf, C_AMBER, C_PANEL, 1u);

    /* Optional AUTO-MIX / FILL / SCT pill */
    if (eng->project.auto_mix && eng->seq.automix.active) {
        md_gfx_fill_rect(g, 163u, 4u, 22u, 15u, C_AMBER);
        md_gfx_draw_text(g, 165u, 8u, md_automix_phase_short(eng->seq.automix.phase), C_BG, C_AMBER, 1u);
    } else if (eng->seq.fill_held) {
        md_gfx_fill_rect(g, 163u, 4u, 22u, 15u, C_ORANGE);
        md_gfx_draw_text(g, 165u, 8u, "FIL", C_BG, C_ORANGE, 1u);
    } else if (eng->seq.scatter_held) {
        md_gfx_fill_rect(g, 163u, 4u, 22u, 15u, C_CYAN);
        md_gfx_draw_text(g, 165u, 8u, "SCT", C_BG, C_CYAN, 1u);
    } else {
        snprintf(hbuf, sizeof(hbuf), "P%u", (unsigned)((eng->project.active_pattern % MD_MAX_PATTERNS) + 1u));
        md_gfx_fill_rect(g, 163u, 4u, 22u, 15u, C_PANEL);
        md_gfx_draw_text(g, 168u, 8u, hbuf, C_MUTED, C_PANEL, 1u);
    }

    /* RUN / STP badge */
    md_gfx_fill_rect(g, 188u, 4u, 48u, 15u, eng->seq.running ? C_GREEN : C_RED);
    md_gfx_draw_text(g, 203u, 8u, eng->seq.running ? "RUN" : "STP",
                     eng->seq.running ? C_BG : C_TXT,
                     eng->seq.running ? C_GREEN : C_RED, 1u);

    ui->last_running = eng->seq.running;
    ui->last_play_part = eng->seq.part;
    ui->last_fill_held = eng->seq.fill_held;
}

static void draw_footer(md_gfx_t *g, const md_ui_t *ui, const char *hint)
{
    md_gfx_fill_rect(g, 0u, 217u, MD_UI_W, 1u, C_ORANGE);
    if (ui->chop_white < 16u || ui->chop_black < 11u) {
        char cbuf[38];
        if (ui->chop_white < 16u && ui->chop_black < 11u) {
            snprintf(cbuf, sizeof(cbuf), "CHOP:%s + %s",
                     md_chop_white_name(ui->chop_white), md_chop_black_name(ui->chop_black));
        } else if (ui->chop_white < 16u) {
            snprintf(cbuf, sizeof(cbuf), "CHOP LIVE: %s", md_chop_white_name(ui->chop_white));
        } else {
            snprintf(cbuf, sizeof(cbuf), "CHOP FX: %s", md_chop_black_name(ui->chop_black));
        }
        md_gfx_fill_rect(g, 0u, 218u, MD_UI_W, 18u, C_AMBER);
        md_gfx_draw_text(g, 6u, 224u, cbuf, C_BG, C_AMBER, 1u);
        return;
    }
    md_gfx_fill_rect(g, 0u, 218u, MD_UI_W, 18u, C_HDR);
    if (hint) {
        md_gfx_draw_text(g, 6u, 224u, hint, C_TXT, C_HDR, 1u);
    }
}

static void draw_hold_ring_modal(md_gfx_t *g, const md_ui_t *ui)
{
    if (!ui->hold_overlay_visible || ui->active_hold == MD_HOLD_NONE) return;
    const char *title = "HOLD CONFIRM";
    const char *sub   = "KEEP HOLDING";
    uint16_t ring_col = C_AMBER;
    switch (ui->active_hold) {
    case MD_HOLD_CHOP_ALL_100:  title = "CHOP MIX"; sub = "ALL CHOP 100%"; ring_col = C_AMBER;  break;
    case MD_HOLD_NEW_FULL_BEAT: title = "BEAT GEN"; sub = "NEW FULL BEAT"; ring_col = C_ORANGE; break;
    case MD_HOLD_OPEN_MAIN:     title = "MAIN CTL"; sub = "OPEN MAIN";     ring_col = C_GREEN;  break;
    case MD_HOLD_RANDOM_TRACK:  title = "SEQ RAND"; sub = "RANDOM TRACK";  ring_col = C_CYAN;   break;
    case MD_HOLD_PATTERN_VAR:   title = "ARP VAR";  sub = "VARIATION";     ring_col = C_AMBER;  break;
    default: break;
    }
    md_gfx_fill_rect(g, 48u, 58u, 144u, 118u, C_PANEL);
    md_gfx_draw_rect(g, 48u, 58u, 144u, 118u, ring_col);
    md_gfx_fill_rect(g, 50u, 60u, 140u, 15u, C_HDR);
    md_gfx_draw_text(g, 60u, 64u, title, ring_col, C_HDR, 1u);

    md_gfx_draw_circle_ring(g, 120, 116, 26, 4, ui->hold_pct, ring_col, C_DARK);
    char pbuf[8];
    snprintf(pbuf, sizeof(pbuf), "%3u%%", (unsigned)ui->hold_pct);
    md_gfx_draw_text(g, 108u, 113u, pbuf, C_TXT, C_PANEL, 1u);
    md_gfx_draw_text(g, 68u, 158u, sub, C_AMBER, C_PANEL, 1u);
}

static void compute_hold_bar(const md_ui_t *ui, uint16_t *out_w, uint16_t *out_col)
{
    uint32_t ms = 0u;
    uint32_t thr = MD_UI_HOLD_MS;
    uint16_t col = C_BG;
    if (ui->rec_held && !ui->rec_hold_fired) {
        ms = ui->rec_hold_ms;
        col = C_AMBER;
    } else if (ui->glo_held && !ui->glo_hold_fired) {
        ms = ui->glo_hold_ms;
        col = C_ORANGE;
    } else if (ui->home_held && !ui->home_hold_fired) {
        ms = ui->home_hold_ms;
        thr = 500u;
        col = C_GREEN;
    } else if (ui->seq_held && !ui->seq_hold_fired) {
        ms = ui->seq_hold_ms;
        col = C_CYAN;
    } else if (ui->arp_held && !ui->arp_hold_fired) {
        ms = ui->arp_hold_ms;
        col = C_AMBER;
    }
    if (ms > 0u) {
        uint32_t w = (ms * MD_UI_W) / thr;
        if (w < 4u) w = 4u;
        if (w > MD_UI_W) w = MD_UI_W;
        *out_w = (uint16_t)w;
        *out_col = col;
    } else {
        *out_w = 0u;
        *out_col = C_BG;
    }
}

static void draw_hold_bar(md_ui_t *ui, bool force)
{
    uint16_t w = 0u, col = C_BG;
    compute_hold_bar(ui, &w, &col);
    if (!force && w == ui->last_hold_bar_w && col == ui->last_hold_bar_col) return;

    md_gfx_t *g = &ui->gfx;
    if (w > 0u) {
        md_gfx_fill_rect(g, 0u, 236u, w, 4u, col);
        if (w < MD_UI_W) md_gfx_fill_rect(g, w, 236u, (uint16_t)(MD_UI_W - w), 4u, C_DARK);
    } else {
        md_gfx_fill_rect(g, 0u, 236u, MD_UI_W, 4u, C_BG);
    }
    ui->last_hold_bar_w = w;
    ui->last_hold_bar_col = col;
}

static uint8_t current_play_step(const md_engine_t *eng, const md_part_t *pt, uint8_t trk)
{
    if (!eng->seq.running) return 255u;
    uint8_t tlen = pt->track_len[trk];
    if (tlen < 1u || tlen > MD_MAX_STEPS) tlen = 16u;
    uint32_t c = (eng->seq.count > 0u) ? (eng->seq.count - 1u) : 0u;
    return (uint8_t)(c % tlen);
}

static void draw_step_pad(md_gfx_t *g, const md_part_t *pt, uint8_t trk, uint8_t step_page,
                          uint16_t i, uint8_t play_step, uint8_t selected_step)
{
    uint16_t gx = (uint16_t)(8u + (i % 8u) * 28u);
    uint16_t gy = (uint16_t)(66u + (i / 8u) * 39u);
    uint8_t sidx = (uint8_t)((step_page & 1u) * 16u + i);
    uint8_t tlen = pt->track_len[trk] ? pt->track_len[trk] : 8u;
    bool in_range = (sidx < tlen);
    bool is_play = (play_step == sidx);
    bool is_sel = (selected_step == sidx);

    md_step_t st = pt->grid[trk][sidx];
    uint8_t vel = md_step_vel(st);
    uint8_t ratch = md_step_ratchet(st);
    uint16_t grp = (i < 4u) ? C_RED : ((i < 8u) ? C_ORANGE : ((i < 12u) ? C_AMBER : C_TXT));

    uint16_t bg = is_play ? C_HDR : (in_range ? C_PANEL : C_BG);
    uint16_t border = is_play ? C_GREEN : (in_range ? (vel ? grp : C_MUTED) : C_DARK);

    md_gfx_fill_rect(g, gx, gy, 24u, 35u, bg);
    md_gfx_draw_rect(g, gx, gy, 24u, 35u, border);

    /* Top playhead LED bar when active */
    if (is_play) {
        md_gfx_fill_rect(g, (uint16_t)(gx + 2u), (uint16_t)(gy + 2u), 20u, 3u, C_GREEN);
    } else if (is_sel && in_range) {
        md_gfx_fill_rect(g, (uint16_t)(gx + 6u), (uint16_t)(gy + 2u), 12u, 2u, C_CYAN);
    }

    /* Proportional velocity bar (bottom-aligned inside gy+6 .. gy+23) */
    if (vel > 0u && in_range) {
        uint16_t vh = (uint16_t)(3u + ((uint32_t)vel * 14u) / 127u);
        if (vh > 17u) vh = 17u;
        md_gfx_fill_rect(g, (uint16_t)(gx + 4u), (uint16_t)(gy + 23u - vh), 16u, vh, grp);
    } else {
        md_gfx_fill_rect(g, (uint16_t)(gx + 6u), (uint16_t)(gy + 22u), 12u, 1u, in_range ? C_MUTED : C_DARK);
    }

    /* Crisp Accent / Flam / Ratchet indicators at bottom of pad */
    if (in_range) {
        md_gfx_fill_rect(g, (uint16_t)(gx + 3u), (uint16_t)(gy + 26u), 5u, 5u,
                         (st.vel_flags & MD_STEP_ACCENT) ? C_CYAN : C_DARK);
        md_gfx_fill_rect(g, (uint16_t)(gx + 10u), (uint16_t)(gy + 26u), 5u, 5u,
                         (st.vel_flags & MD_STEP_FLAM) ? C_GREEN : C_DARK);
        if (ratch > 1u) {
            uint16_t rc = (ratch >= 4u) ? C_RED : C_AMBER;
            md_gfx_fill_rect(g, (uint16_t)(gx + 17u), (uint16_t)(gy + 26u), 4u, 5u, rc);
        } else {
            md_gfx_fill_rect(g, (uint16_t)(gx + 17u), (uint16_t)(gy + 26u), 4u, 5u, C_DARK);
        }
    }
}

static void draw_param_bar(md_gfx_t *g, uint16_t y, const char *lbl, const char *val_str,
                           int pct_0_100, bool bipolar, uint16_t col)
{
    md_gfx_draw_text(g, 8u, (uint16_t)(y + 2u), lbl, C_TXT, C_BG, 1u);
    md_gfx_draw_rect(g, 52u, (uint16_t)(y + 1u), 134u, 9u, C_MUTED);
    md_gfx_fill_rect(g, 53u, (uint16_t)(y + 2u), 132u, 7u, C_DARK);
    if (bipolar) {
        /* Center-zero pitch bar: pct_0_100 is 0..100 with 50 = center */
        md_gfx_fill_rect(g, 119u, (uint16_t)(y + 2u), 1u, 7u, C_MUTED);
        int delta = pct_0_100 - 50;
        if (delta > 0) {
            uint16_t w = (uint16_t)((delta * 66) / 50);
            if (w > 66u) w = 66u;
            if (w > 0u) md_gfx_fill_rect(g, 120u, (uint16_t)(y + 2u), w, 7u, col);
        } else if (delta < 0) {
            uint16_t w = (uint16_t)(((-delta) * 66) / 50);
            if (w > 66u) w = 66u;
            if (w > 0u) md_gfx_fill_rect(g, (uint16_t)(119u - w), (uint16_t)(y + 2u), w, 7u, col);
        }
    } else {
        int clamped = (pct_0_100 < 0) ? 0 : (pct_0_100 > 100 ? 100 : pct_0_100);
        uint16_t w = (uint16_t)((clamped * 132) / 100);
        if (w > 0u) md_gfx_fill_rect(g, 53u, (uint16_t)(y + 2u), w, 7u, col);
    }
    md_gfx_draw_text(g, 192u, (uint16_t)(y + 2u), val_str, col, C_BG, 1u);
}

static uint8_t peak_to_px(float peak)
{
    float p = md_clampf(peak, 0.0f, 1.0f);
    int px = (int)(p * 100.0f + 0.5f);
    if (px < 0) px = 0;
    if (px > 100) px = 100;
    return (uint8_t)px;
}

static void draw_mixer_peak_strip(md_gfx_t *g, uint8_t row, uint8_t px)
{
    uint16_t y = (uint16_t)(27u + (uint16_t)row * 17u + 10u);
    md_gfx_fill_rect(g, 24u, y, 100u, 3u, C_DARK);
    if (px == 0u) return;
    uint16_t w_g = (px > 72u) ? 72u : px;
    md_gfx_fill_rect(g, 24u, y, w_g, 3u, C_GREEN);
    if (px > 72u) {
        uint16_t w_a = (uint16_t)((px > 90u ? 90u : px) - 72u);
        md_gfx_fill_rect(g, 96u, y, w_a, 3u, C_AMBER);
    }
    if (px > 90u) {
        md_gfx_fill_rect(g, 114u, y, (uint16_t)(px - 90u), 3u, C_RED);
    }
}

/* ---- Cute Quirky "BEAT BOT" Pixel Drummer Mascot ---- */
static void draw_beat_bot_full(md_gfx_t *g, uint16_t cx, uint16_t cy,
                               uint32_t frame, float kick_pk, float snare_pk, float hat_pk, bool playing)
{
    int bounce = (kick_pk > 0.25f) ? 2 : ((playing && ((frame >> 2) & 1u)) ? 1 : 0);
    bool l_hit = (kick_pk > 0.22f) || (playing && ((frame >> 2) & 3u) == 0u);
    bool r_hit = (snare_pk > 0.22f) || (playing && ((frame >> 2) & 3u) == 2u);
    bool blink = ((frame & 63u) == 0u || (frame & 63u) == 1u);

    int hx = (int)cx - 12;
    int hy = (int)cy - 14 + bounce;

    /* Antenna with glowing tempo LED */
    uint16_t ant_c = (hat_pk > 0.20f || (l_hit && r_hit)) ? C_CYAN : ((frame & 4u) ? C_AMBER : C_ORANGE);
    md_gfx_fill_rect(g, (uint16_t)((int)cx - 1), (uint16_t)(hy - 6), 2u, 6u, C_MUTED);
    md_gfx_fill_rect(g, (uint16_t)((int)cx - 2), (uint16_t)(hy - 9), 4u, 4u, ant_c);

    /* Retro drum-machine robot head + visor */
    md_gfx_fill_rect(g, (uint16_t)hx, (uint16_t)hy, 24u, 15u, C_ORANGE);
    md_gfx_draw_rect(g, (uint16_t)hx, (uint16_t)hy, 24u, 15u, C_TXT);
    md_gfx_fill_rect(g, (uint16_t)(hx + 3), (uint16_t)(hy + 3), 18u, 9u, C_BG);
    /* Ear bolts */
    md_gfx_fill_rect(g, (uint16_t)(hx - 3), (uint16_t)(hy + 5), 3u, 5u, C_AMBER);
    md_gfx_fill_rect(g, (uint16_t)(hx + 24), (uint16_t)(hy + 5), 3u, 5u, C_AMBER);

    /* Expressive LED eyes inside visor */
    uint16_t eye_c = (snare_pk > 0.25f) ? C_AMBER : C_CYAN;
    if (blink) {
        md_gfx_fill_rect(g, (uint16_t)(hx + 5),  (uint16_t)(hy + 7), 5u, 1u, eye_c);
        md_gfx_fill_rect(g, (uint16_t)(hx + 14), (uint16_t)(hy + 7), 5u, 1u, eye_c);
    } else if (kick_pk > 0.25f || snare_pk > 0.25f) {
        /* Happy ^ ^ eyes on beat hit! */
        md_gfx_fill_rect(g, (uint16_t)(hx + 6),  (uint16_t)(hy + 5), 3u, 2u, C_GREEN);
        md_gfx_fill_rect(g, (uint16_t)(hx + 5),  (uint16_t)(hy + 7), 1u, 2u, C_GREEN);
        md_gfx_fill_rect(g, (uint16_t)(hx + 9),  (uint16_t)(hy + 7), 1u, 2u, C_GREEN);
        md_gfx_fill_rect(g, (uint16_t)(hx + 15), (uint16_t)(hy + 5), 3u, 2u, C_GREEN);
        md_gfx_fill_rect(g, (uint16_t)(hx + 14), (uint16_t)(hy + 7), 1u, 2u, C_GREEN);
        md_gfx_fill_rect(g, (uint16_t)(hx + 18), (uint16_t)(hy + 7), 1u, 2u, C_GREEN);
    } else {
        md_gfx_fill_rect(g, (uint16_t)(hx + 6),  (uint16_t)(hy + 5), 4u, 4u, eye_c);
        md_gfx_fill_rect(g, (uint16_t)(hx + 14), (uint16_t)(hy + 5), 4u, 4u, eye_c);
        md_gfx_fill_rect(g, (uint16_t)(hx + 7),  (uint16_t)(hy + 6), 1u, 1u, C_TXT);
        md_gfx_fill_rect(g, (uint16_t)(hx + 15), (uint16_t)(hy + 6), 1u, 1u, C_TXT);
    }

    /* Chest chassis with mini 4-LED step-sequencer belly */
    int by = hy + 16;
    md_gfx_fill_rect(g, (uint16_t)(hx + 2), (uint16_t)by, 20u, 12u, C_PANEL);
    md_gfx_draw_rect(g, (uint16_t)(hx + 2), (uint16_t)by, 20u, 12u, C_MUTED);
    for (int d = 0; d < 4; ++d) {
        uint16_t dc = (((frame >> 2) & 3u) == (uint32_t)d) ? C_GREEN : ((d == 0) ? C_RED : C_DARK);
        md_gfx_fill_rect(g, (uint16_t)(hx + 5 + d * 4), (uint16_t)(by + 4), 2u, 4u, dc);
    }

    /* Animated left & right drumming arms with drumsticks + spark! */
    int ly = by + (l_hit ? 4 : -4);
    int ry = by + (r_hit ? 4 : -4);
    md_gfx_fill_rect(g, (uint16_t)(hx - 8), (uint16_t)(by + 2), 10u, 3u, C_AMBER);
    md_gfx_fill_rect(g, (uint16_t)(hx - 14), (uint16_t)ly, 8u, 2u, C_TXT);
    md_gfx_fill_rect(g, (uint16_t)(hx - 16), (uint16_t)(ly - 1), 3u, 4u, C_CYAN);

    md_gfx_fill_rect(g, (uint16_t)(hx + 22), (uint16_t)(by + 2), 10u, 3u, C_AMBER);
    md_gfx_fill_rect(g, (uint16_t)(hx + 30), (uint16_t)ry, 8u, 2u, C_TXT);
    md_gfx_fill_rect(g, (uint16_t)(hx + 37), (uint16_t)(ry - 1), 3u, 4u, C_CYAN);

    /* Little red/white snare drum & amber hihat cymbal right beside him */
    md_gfx_fill_rect(g, (uint16_t)(hx - 22), (uint16_t)(by + 7), 14u, 7u, C_RED);
    md_gfx_fill_rect(g, (uint16_t)(hx - 22), (uint16_t)(by + 7), 14u, 2u, C_TXT);
    md_gfx_fill_rect(g, (uint16_t)(hx + 32), (uint16_t)(by + 7), 14u, 2u, C_AMBER);
    md_gfx_fill_rect(g, (uint16_t)(hx + 38), (uint16_t)(by + 9), 2u, 6u, C_MUTED);

    if (l_hit) {
        md_gfx_fill_rect(g, (uint16_t)(hx - 18), (uint16_t)(by + 1), 2u, 2u, C_AMBER);
        md_gfx_fill_rect(g, (uint16_t)(hx - 13), (uint16_t)(by + 0), 2u, 2u, C_TXT);
    }
    if (r_hit) {
        md_gfx_fill_rect(g, (uint16_t)(hx + 38), (uint16_t)(by + 1), 2u, 2u, C_CYAN);
        md_gfx_fill_rect(g, (uint16_t)(hx + 43), (uint16_t)(by + 0), 2u, 2u, C_TXT);
    }
}

static void draw_beat_bot_mini(md_gfx_t *g, uint16_t x, uint16_t y,
                               uint32_t frame, float kick_pk, float snare_pk, bool playing, bool hyper)
{
    md_gfx_fill_rect(g, x, y, 22u, 15u, C_BG);
    uint32_t f = hyper ? (frame * 2u) : frame;
    int b = (hyper ? (int)(f & 1u) : ((kick_pk > 0.22f) ? 1 : 0));
    uint16_t ant_c = hyper ? C_AMBER : ((snare_pk > 0.22f) ? C_GREEN : (playing ? C_AMBER : C_MUTED));
    md_gfx_fill_rect(g, (uint16_t)(x + 10u), (uint16_t)(y + b), 2u, 2u, ant_c);
    md_gfx_fill_rect(g, (uint16_t)(x + 3u),  (uint16_t)(y + 2u + b), 16u, 10u, hyper ? C_AMBER : C_ORANGE);
    md_gfx_fill_rect(g, (uint16_t)(x + 5u),  (uint16_t)(y + 4u + b), 12u, 6u, C_BG);
    bool blink = !hyper && ((f & 63u) == 0u || (f & 63u) == 1u);
    uint16_t ec = hyper ? C_ORANGE : ((kick_pk > 0.22f) ? C_GREEN : ((snare_pk > 0.22f) ? C_AMBER : C_CYAN));
    if (blink) {
        md_gfx_fill_rect(g, (uint16_t)(x + 6u),  (uint16_t)(y + 7u + b), 3u, 1u, ec);
        md_gfx_fill_rect(g, (uint16_t)(x + 13u), (uint16_t)(y + 7u + b), 3u, 1u, ec);
    } else {
        md_gfx_fill_rect(g, (uint16_t)(x + 6u),  (uint16_t)(y + 5u + b), 3u, 3u, ec);
        md_gfx_fill_rect(g, (uint16_t)(x + 13u), (uint16_t)(y + 5u + b), 3u, 3u, ec);
    }
    /* Drumstick flick: hyper-drummer blurs BOTH sticks with sparks! */
    if (hyper) {
        md_gfx_fill_rect(g, (uint16_t)(x + 0u),  (uint16_t)(y + 3u + (f & 3u)), 2u, 4u, C_CYAN);
        md_gfx_fill_rect(g, (uint16_t)(x + 20u), (uint16_t)(y + 6u - (f & 3u)), 2u, 4u, C_AMBER);
    } else if (playing && ((f >> 2) & 1u)) {
        md_gfx_fill_rect(g, (uint16_t)(x + 0u), (uint16_t)(y + 5u), 2u, 3u, C_TXT);
    } else if (playing) {
        md_gfx_fill_rect(g, (uint16_t)(x + 20u), (uint16_t)(y + 5u), 2u, 3u, C_TXT);
    }
}

/* ---------- Main Render Entry Point ---------- */

void md_ui_render(md_ui_t *ui, const md_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;
    md_gfx_t *g = &ui->gfx;

    if (ui->page == MD_PAGE_SCREENSAVER) {
        if (ui->needs_full_redraw) {
            md_gfx_fill_rect(g, 0u, 0u, MD_UI_W, MD_UI_H, C_BG);
            md_gfx_draw_text(g, 14u, 10u, "MOONDRUM // BEAT-BOT", C_ORANGE, C_BG, 1u);
            md_gfx_draw_text(g, 24u, 224u, "TOUCH ANY KEY TO RETURN", C_MUTED, C_BG, 1u);
            ui->needs_full_redraw = false;
        }
        /* Beat-Bot drumming live in top stage */
        md_gfx_fill_rect(g, 60u, 26u, 120u, 48u, C_BG);
        draw_beat_bot_full(g, 120u, 52u, ui->anim_frame,
                           eng->mixer.peak[MD_TRK_BD],
                           eng->mixer.peak[MD_TRK_SD] + eng->mixer.peak[MD_TRK_CP],
                           eng->mixer.peak[MD_TRK_CH] + eng->mixer.peak[MD_TRK_OH],
                           eng->seq.running);

        /* Real-time Oscilloscope */
        md_gfx_fill_rect(g, 12u, 78u, 216u, 96u, C_PANEL);
        md_gfx_draw_rect(g, 12u, 78u, 216u, 96u, C_ORANGE);
        uint32_t st = eng->scope_pos;
        for (uint16_t x = 0u; x < 212u; ++x) {
            float s = eng->scope_buf[(st + (x * MD_SCOPE_LEN) / 212u) & (MD_SCOPE_LEN - 1u)];
            int y = 126 - (int)(md_clampf(s, -1.0f, 1.0f) * 40.0f);
            md_gfx_fill_rect(g, (uint16_t)(14u + x), (uint16_t)y, 1u, 2u, (md_fabsf(s) > 0.65f) ? C_ORANGE : C_GREEN);
        }

        /* 8-Instrument live mini VFD bars below scope */
        md_gfx_fill_rect(g, 12u, 180u, 216u, 36u, C_BG);
        for (int ii = 0; ii < 8; ++ii) {
            uint16_t bx = (uint16_t)(16u + ii * 26u);
            uint8_t itrk = k_inst_tracks[ii];
            int h = (int)(md_clampf(eng->mixer.peak[itrk], 0.0f, 1.0f) * 24.0f + 0.5f);
            if (h > 24) h = 24;
            md_gfx_fill_rect(g, bx, 182u, 18u, 24u, C_DARK);
            if (h > 0) md_gfx_fill_rect(g, bx, (uint16_t)(206 - h), 18u, (uint16_t)h, (ii == 0) ? C_RED : C_ORANGE);
            md_gfx_draw_text(g, (uint16_t)(bx + 3u), 208u, k_inst_short[ii], C_MUTED, C_BG, 1u);
        }
        return;
    }

    /* Fast dirty-rect partial updates when full redraw is not needed */
    if (!ui->needs_full_redraw) {
        if (ui->page == MD_PAGE_SPLASH) {
            if (ui->anim_dirty) {
                md_gfx_fill_rect(g, 60u, 18u, 120u, 48u, C_BG);
                draw_beat_bot_full(g, 120u, 44u, ui->anim_frame, 0.0f, 0.0f, 0.0f, true);
                uint16_t pbg = ((ui->anim_frame >> 3) & 1u) ? C_ORANGE : C_AMBER;
                md_gfx_fill_rect(g, 36u, 162u, 168u, 18u, pbg);
                md_gfx_draw_text(g, 44u, 168u, "PRESS ANY KEY TO START", C_BG, pbg, 1u);
                ui->anim_dirty = false;
            }
            return;
        }

        if (eng->seq.running != ui->last_running ||
            eng->seq.part != ui->last_play_part ||
            eng->seq.fill_held != ui->last_fill_held) {
            draw_header(ui, eng);
        }

        if (ui->page == MD_PAGE_STEPS) {
            uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
            const md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
            uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
            uint8_t play_step = current_play_step(eng, pt, trk);
            if (play_step != ui->last_play_step) {
                uint8_t page_base = (uint8_t)((ui->step_page & 1u) * 16u);
                if (ui->last_play_step >= page_base && ui->last_play_step < page_base + 16u) {
                    draw_step_pad(g, pt, trk, ui->step_page, (uint16_t)(ui->last_play_step - page_base),
                                  play_step, ui->selected_step);
                }
                if (play_step >= page_base && play_step < page_base + 16u) {
                    draw_step_pad(g, pt, trk, ui->step_page, (uint16_t)(play_step - page_base),
                                  play_step, ui->selected_step);
                }
                ui->last_play_step = play_step;
            }
            if (ui->anim_dirty && !ui->page_mute_held) {
                draw_beat_bot_mini(g, 168u, 47u, ui->anim_frame,
                                   eng->mixer.peak[MD_TRK_BD],
                                   eng->mixer.peak[MD_TRK_SD] + eng->mixer.peak[MD_TRK_CP],
                                   eng->seq.running, false);
                ui->anim_dirty = false;
            }
        } else if (ui->page == MD_PAGE_CHOP) {
            if (ui->anim_dirty) {
                bool chop_hot = (ui->chop_white < 16u || ui->chop_black < 11u);
                draw_beat_bot_mini(g, 204u, 186u, ui->anim_frame,
                                   eng->mixer.peak[MD_TRK_BD],
                                   eng->mixer.peak[MD_TRK_SD] + eng->mixer.peak[MD_TRK_CP],
                                   eng->seq.running, chop_hot);
                ui->anim_dirty = false;
            }
        } else if (ui->page == MD_PAGE_MIXER && !ui->mixer_sends_mode) {
            for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
                uint8_t px = peak_to_px(eng->mixer.peak[i]);
                if (px != ui->last_meter_px[i]) {
                    draw_mixer_peak_strip(g, i, px);
                    ui->last_meter_px[i] = px;
                }
            }
            ui->anim_dirty = false;
        } else {
            ui->anim_dirty = false;
        }

        if (ui->hold_overlay_visible) {
            draw_hold_ring_modal(g, ui);
        }
        draw_hold_bar(ui, false);
        return;
    }

    md_gfx_fill_rect(g, 0u, 0u, MD_UI_W, MD_UI_H, C_BG);

    if (ui->page == MD_PAGE_SPLASH) {
        md_gfx_draw_rect(g, 6u, 6u, 228u, 228u, C_ORANGE);
        draw_beat_bot_full(g, 120u, 44u, ui->anim_frame, 0.0f, 0.0f, 0.0f, true);
        md_gfx_draw_text(g, 42u, 76u, "MOONDRUM", C_ORANGE, C_BG, 3u);
        md_gfx_draw_text(g, 42u, 112u, "HYBRID RHYTHM MACHINE", C_CYAN, C_BG, 1u);
        md_gfx_draw_text(g, 34u, 130u, "808+909 + 27-KEY CHOP FX", C_AMBER, C_BG, 1u);
        md_gfx_fill_rect(g, 36u, 162u, 168u, 18u, C_ORANGE);
        md_gfx_draw_text(g, 44u, 168u, "PRESS ANY KEY TO START", C_BG, C_ORANGE, 1u);
        md_gfx_draw_text(g, 38u, 214u, MD_ABOUT_AUTHOR, C_MUTED, C_BG, 1u);
        ui->needs_full_redraw = false;
        ui->anim_dirty = false;
        return;
    }

    draw_header(ui, eng);

    char buf[48];
    const char *footer = "HOME:MIX  SEQ:STEPS  GLO:LEN";
    uint8_t trk = ui->selected_track % MD_NUM_TRACKS;
    const md_voice_params_t *vp = &eng->project.voices[trk];

    if (ui->page == MD_PAGE_STEPS) {
        uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
        const md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
        uint8_t play_step = current_play_step(eng, pt, trk);
        int inst = track_to_inst_idx(trk);

        /* 8-Instrument Black-Key Strip (OP1..GLO -> BD CP SD CH OH RD CR RM) */
        for (int ii = 0; ii < 8; ++ii) {
            uint16_t ix = (uint16_t)(4u + (uint16_t)ii * 29u);
            uint8_t itrk = k_inst_tracks[ii];
            bool sel = (itrk == trk);
            bool muted = (eng->project.mute_mask & (1u << itrk)) != 0u;
            uint16_t bg = muted ? C_DARK : (sel ? C_ORANGE : C_PANEL);
            uint16_t brd = ui->page_mute_held ? C_RED : (muted ? C_RED : (sel ? C_TXT : C_MUTED));
            uint16_t fg = muted ? C_RED : (sel ? C_BG : C_TXT);
            md_gfx_fill_rect(g, ix, 27u, 27u, 18u, bg);
            md_gfx_draw_rect(g, ix, 27u, 27u, 18u, brd);
            md_gfx_draw_text(g, (uint16_t)(ix + 7u), 32u, k_inst_short[ii], fg, bg, 1u);
            if (muted) {
                md_gfx_fill_rect(g, (uint16_t)(ix + 21u), 29u, 4u, 4u, C_RED);
            }
        }

        /* Selected Instrument + Preset + Loop Length Banner */
        const char *pname = (inst >= 0)
            ? k_inst_presets[inst][vp->preset_idx % MD_PRESETS_PER_INST].name
            : k_chars[vp->character % 3u];
        if (ui->page_mute_held) {
            md_gfx_draw_text(g, 8u, 50u, "MUTE MODE: PRESS OP1..GLO", C_RED, C_BG, 1u);
        } else if (inst >= 0) {
            snprintf(buf, sizeof(buf), "%s:%s [%s]", k_inst_keylbl[inst], k_inst_names[inst], pname);
            md_gfx_draw_text(g, 6u, 50u, buf, C_AMBER, C_BG, 1u);
        } else {
            snprintf(buf, sizeof(buf), "%s [%s]", md_track_name(trk, vp->alt_voice != 0u), pname);
            md_gfx_draw_text(g, 6u, 50u, buf, C_AMBER, C_BG, 1u);
        }
        {
            uint8_t cur_len = pt->track_len[trk] ? pt->track_len[trk] : 8u;
            if (cur_len > 16u) {
                snprintf(buf, sizeof(buf), "L:%2u P%u", (unsigned)cur_len, (unsigned)((ui->step_page & 1u) + 1u));
            } else {
                snprintf(buf, sizeof(buf), "LEN:%2u", (unsigned)cur_len);
            }
            md_gfx_draw_text(g, 192u, 50u, buf, C_CYAN, C_BG, 1u);
            if (!ui->page_mute_held) {
                draw_beat_bot_mini(g, 168u, 47u, ui->anim_frame,
                                   eng->mixer.peak[MD_TRK_BD],
                                   eng->mixer.peak[MD_TRK_SD] + eng->mixer.peak[MD_TRK_CP],
                                   eng->seq.running, false);
            }
            ui->anim_dirty = false;
        }

        /* 16-Step Drum Sequencer Pads (16 white keys) */
        for (uint16_t i = 0u; i < 16u; ++i) {
            draw_step_pad(g, pt, trk, ui->step_page, i, play_step, ui->selected_step);
        }
        ui->last_play_step = play_step;

        /* 4 Live Instrument Parameter Bars (exact mirror of K1..K4) */
        char vbuf[12];
        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->level);
        draw_param_bar(g, 146u, "K1 VOL", vbuf, (int)vp->level, false, C_GREEN);

        snprintf(vbuf, sizeof(vbuf), "%s%dST", (vp->tune > 0 ? "+" : ""), (int)vp->tune);
        draw_param_bar(g, 160u, "K2 PIT", vbuf, ((int)vp->tune + 24) * 100 / 48, true, C_CYAN);

        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->decay);
        draw_param_bar(g, 174u, "K3 DEC", vbuf, (int)vp->decay, false, C_AMBER);

        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->warm);
        draw_param_bar(g, 188u, "K4 WRM", vbuf, (int)vp->warm, false, C_ORANGE);

        md_gfx_draw_text(g, 6u, 205u, "PRE:SND ALG:GRV SEL:BPM OCT:PAT", C_MUTED, C_BG, 1u);
        footer = "K1:VOL K2:PIT K3:DEC K4:WRM";

    } else if (ui->page == MD_PAGE_VOICE) {
        int inst = track_to_inst_idx(trk);
        const char *iname = (inst >= 0) ? k_inst_names[inst] : md_track_name(trk, vp->alt_voice != 0u);
        const char *pname = (inst >= 0)
            ? k_inst_presets[inst][vp->preset_idx % MD_PRESETS_PER_INST].name
            : k_chars[vp->character % 3u];
        snprintf(buf, sizeof(buf), "VOICE: %s  [%s]", iname, pname);
        md_gfx_draw_text(g, 10u, 32u, buf, C_ORANGE, C_BG, 1u);
        snprintf(buf, sizeof(buf), "ENGINE:%s  PRESET:%u/%u",
                 k_chars[vp->character % 3u],
                 (unsigned)((vp->preset_idx % MD_PRESETS_PER_INST) + 1u),
                 (unsigned)MD_PRESETS_PER_INST);
        md_gfx_draw_text(g, 10u, 50u, buf, C_CYAN, C_BG, 1u);

        char vbuf[12];
        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->level);
        draw_param_bar(g, 74u,  "K1 VOL", vbuf, (int)vp->level, false, C_GREEN);
        snprintf(vbuf, sizeof(vbuf), "%s%dST", (vp->tune > 0 ? "+" : ""), (int)vp->tune);
        draw_param_bar(g, 94u,  "K2 PIT", vbuf, ((int)vp->tune + 24) * 100 / 48, true, C_CYAN);
        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->decay);
        draw_param_bar(g, 114u, "K3 DEC", vbuf, (int)vp->decay, false, C_AMBER);
        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->warm);
        draw_param_bar(g, 134u, "K4 WRM", vbuf, (int)vp->warm, false, C_ORANGE);

        snprintf(buf, sizeof(buf), "PAN:%s%d  DLY:%u%%  REV:%u%%",
                 (vp->pan > 0 ? "+" : ""), (int)vp->pan, (unsigned)vp->send_delay, (unsigned)vp->send_reverb);
        md_gfx_draw_text(g, 10u, 162u, buf, C_CYAN, C_BG, 1u);
        md_gfx_draw_text(g, 10u, 182u, "PRE:NEXT PRESET  OP1..GLO:INST", C_AMBER, C_BG, 1u);
        md_gfx_draw_text(g, 10u, 198u, "HOME:MIX  ENV:SENDS  SEQ:STEPS", C_MUTED, C_BG, 1u);
        footer = "K1:VOL K2:PIT K3:DEC K4:WRM";

    } else if (ui->page == MD_PAGE_MIXER) {
        if (!ui->mixer_sends_mode) {
            for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
                uint16_t y = (uint16_t)(27u + (uint16_t)i * 17u);
                bool sel = (i == trk);
                bool muted = (eng->project.mute_mask & (1u << i)) != 0u;
                bool solo = (eng->project.solo_mask & (1u << i)) != 0u;
                uint16_t rbg = sel ? C_PANEL : C_BG;

                md_gfx_fill_rect(g, 2u, y, 236u, 15u, rbg);
                if (sel) md_gfx_fill_rect(g, 2u, y, 3u, 15u, C_ORANGE);

                md_gfx_draw_text(g, 7u, (uint16_t)(y + 4u),
                                 md_track_name(i, eng->project.voices[i].alt_voice != 0u),
                                 sel ? C_ORANGE : (muted ? C_MUTED : C_TXT), rbg, 1u);

                /* Volume bar (0..100 px) */
                md_gfx_draw_rect(g, 23u, (uint16_t)(y + 1u), 102u, 8u, sel ? C_TXT : C_MUTED);
                md_gfx_fill_rect(g, 24u, (uint16_t)(y + 2u), 100u, 6u, C_DARK);
                uint16_t lv = eng->project.voices[i].level;
                if (lv > 100u) lv = 100u;
                if (lv > 0u) {
                    md_gfx_fill_rect(g, 24u, (uint16_t)(y + 2u), lv, 6u,
                                     muted ? C_MUTED : (solo ? C_AMBER : C_CYAN));
                }

                /* Live peak meter right beneath volume bar */
                uint8_t px = peak_to_px(eng->mixer.peak[i]);
                draw_mixer_peak_strip(g, i, px);
                ui->last_meter_px[i] = px;

                /* Numeric level */
                snprintf(buf, sizeof(buf), "%3u", (unsigned)eng->project.voices[i].level);
                md_gfx_draw_text(g, 129u, (uint16_t)(y + 4u), buf, sel ? C_TXT : C_MUTED, rbg, 1u);

                /* M badge */
                md_gfx_fill_rect(g, 152u, (uint16_t)(y + 2u), 16u, 11u, muted ? C_RED : C_DARK);
                md_gfx_draw_rect(g, 152u, (uint16_t)(y + 2u), 16u, 11u, muted ? C_RED : C_MUTED);
                md_gfx_draw_text(g, 157u, (uint16_t)(y + 4u), "M", muted ? C_TXT : C_MUTED,
                                 muted ? C_RED : C_DARK, 1u);

                /* S badge */
                md_gfx_fill_rect(g, 172u, (uint16_t)(y + 2u), 16u, 11u, solo ? C_GREEN : C_DARK);
                md_gfx_draw_rect(g, 172u, (uint16_t)(y + 2u), 16u, 11u, solo ? C_GREEN : C_MUTED);
                md_gfx_draw_text(g, 177u, (uint16_t)(y + 4u), "S", solo ? C_BG : C_MUTED,
                                 solo ? C_GREEN : C_DARK, 1u);

                /* Compact pan readout */
                int pan = (int)eng->project.voices[i].pan;
                if (pan == 0) snprintf(buf, sizeof(buf), " C ");
                else if (pan < 0) snprintf(buf, sizeof(buf), "L%2d", -pan);
                else snprintf(buf, sizeof(buf), "R%2d", pan);
                md_gfx_draw_text(g, 194u, (uint16_t)(y + 4u), buf, C_AMBER, rbg, 1u);
                if (eng->project.voices[i].wave_bus) {
                    md_gfx_draw_text(g, 224u, (uint16_t)(y + 4u), "W", C_CYAN, rbg, 1u);
                }
            }
            footer = "K1:TRK K2:VOL K3:MUTE K4:SOLO";
        } else {
            for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
                uint16_t y = (uint16_t)(27u + (uint16_t)i * 17u);
                bool sel = (i == trk);
                uint16_t rbg = sel ? C_PANEL : C_BG;
                md_gfx_fill_rect(g, 2u, y, 236u, 15u, rbg);
                if (sel) md_gfx_fill_rect(g, 2u, y, 3u, 15u, C_ORANGE);

                md_gfx_draw_text(g, 7u, (uint16_t)(y + 4u),
                                 md_track_name(i, eng->project.voices[i].alt_voice != 0u),
                                 sel ? C_ORANGE : C_TXT, rbg, 1u);

                int pan = (int)eng->project.voices[i].pan;
                if (pan == 0) snprintf(buf, sizeof(buf), "P: C ");
                else if (pan < 0) snprintf(buf, sizeof(buf), "P:L%2d", -pan);
                else snprintf(buf, sizeof(buf), "P:R%2d", pan);
                md_gfx_draw_text(g, 26u, (uint16_t)(y + 4u), buf, C_AMBER, rbg, 1u);

                uint16_t dw = (uint16_t)((eng->project.voices[i].send_delay * 44u) / 100u);
                md_gfx_draw_rect(g, 64u, (uint16_t)(y + 3u), 46u, 9u, sel ? C_TXT : C_MUTED);
                md_gfx_fill_rect(g, 65u, (uint16_t)(y + 4u), 44u, 7u, C_DARK);
                if (dw > 0u) md_gfx_fill_rect(g, 65u, (uint16_t)(y + 4u), dw, 7u, C_CYAN);
                snprintf(buf, sizeof(buf), "D%2u", (unsigned)eng->project.voices[i].send_delay);
                md_gfx_draw_text(g, 114u, (uint16_t)(y + 4u), buf, C_CYAN, rbg, 1u);

                uint16_t rw = (uint16_t)((eng->project.voices[i].send_reverb * 44u) / 100u);
                md_gfx_draw_rect(g, 146u, (uint16_t)(y + 3u), 46u, 9u, sel ? C_TXT : C_MUTED);
                md_gfx_fill_rect(g, 147u, (uint16_t)(y + 4u), 44u, 7u, C_DARK);
                if (rw > 0u) md_gfx_fill_rect(g, 147u, (uint16_t)(y + 4u), rw, 7u, C_GREEN);
                snprintf(buf, sizeof(buf), "R%2u", (unsigned)eng->project.voices[i].send_reverb);
                md_gfx_draw_text(g, 196u, (uint16_t)(y + 4u), buf, C_GREEN, rbg, 1u);
            }
            footer = "K1:TRK K2:PAN K3:DLY K4:REV";
        }

    } else if (ui->page == MD_PAGE_LENGTH) {
        uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
        const md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];

        snprintf(buf, sizeof(buf), "%s  PART MAX:%2u  ALL:%2u",
                 ui->edit_part ? "EDIT:B" : "EDIT:A",
                 (unsigned)pt->steps,
                 (unsigned)k_len_presets[ui->len_preset_idx & 7u]);
        md_gfx_draw_text(g, 8u, 28u, buf, C_AMBER, C_BG, 1u);

        for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
            uint16_t y = (uint16_t)(40u + (uint16_t)i * 16u);
            bool sel = (i == trk);
            uint8_t tlen = pt->track_len[i];
            if (tlen < 1u || tlen > MD_MAX_STEPS) tlen = 16u;
            bool poly = (tlen != pt->steps);
            uint16_t rbg = sel ? C_PANEL : C_BG;

            md_gfx_fill_rect(g, 2u, y, 236u, 14u, rbg);
            if (sel) md_gfx_fill_rect(g, 2u, y, 3u, 14u, C_ORANGE);

            md_gfx_draw_text(g, 8u, (uint16_t)(y + 3u),
                             md_track_name(i, eng->project.voices[i].alt_voice != 0u),
                             sel ? C_ORANGE : C_TXT, rbg, 1u);

            /* 128px length bar = 2px per step (1..64) with 16-step beat guides */
            md_gfx_draw_rect(g, 26u, (uint16_t)(y + 2u), 130u, 10u, sel ? C_TXT : C_MUTED);
            md_gfx_fill_rect(g, 27u, (uint16_t)(y + 3u), 128u, 8u, C_DARK);
            uint16_t bw = (uint16_t)((uint16_t)tlen * 2u);
            if (bw > 128u) bw = 128u;
            md_gfx_fill_rect(g, 27u, (uint16_t)(y + 3u), bw, 8u,
                             sel ? C_ORANGE : (poly ? C_CYAN : C_GREEN));
            /* Bar divider ticks at 16, 32, 48 */
            md_gfx_fill_rect(g, 59u, (uint16_t)(y + 3u), 1u, 8u, C_BG);
            md_gfx_fill_rect(g, 91u, (uint16_t)(y + 3u), 1u, 8u, C_BG);
            md_gfx_fill_rect(g, 123u, (uint16_t)(y + 3u), 1u, 8u, C_BG);

            snprintf(buf, sizeof(buf), "%2u", (unsigned)tlen);
            md_gfx_draw_text(g, 162u, (uint16_t)(y + 3u), buf, sel ? C_TXT : C_AMBER, rbg, 1u);
            if (poly) {
                md_gfx_draw_text(g, 182u, (uint16_t)(y + 3u), "POLY", C_CYAN, rbg, 1u);
            } else {
                snprintf(buf, sizeof(buf), "%u/64", (unsigned)tlen);
                md_gfx_draw_text(g, 182u, (uint16_t)(y + 3u), buf, C_MUTED, rbg, 1u);
            }
        }
        footer = "K1:TRK K2:PRE K3:LEN K4:ALL";

    } else if (ui->page == MD_PAGE_CHOP) {
        static const uint16_t k_gcol[4] = { C_RED, C_ORANGE, C_AMBER, C_CYAN };
        bool chop_hot = (ui->chop_white < 16u || ui->chop_black < 11u);
        md_gfx_draw_text(g, 8u, 29u, "27-KEY LIVE CHOP MIXER", C_AMBER, C_BG, 1u);

        for (uint8_t grp = 0u; grp < MD_CHOP_NUM_GROUPS; ++grp) {
            uint8_t cm = eng->project.chop_mix[grp];
            uint16_t sx = (uint16_t)(8u + grp * 58u);
            bool on = (cm > 0u);
            md_gfx_fill_rect(g, sx, 42u, 52u, 132u, C_PANEL);
            md_gfx_draw_rect(g, sx, 42u, 52u, 132u, on ? k_gcol[grp] : C_MUTED);
            md_gfx_draw_text(g, (uint16_t)(sx + 6u), 46u, md_chop_group_name(grp),
                             on ? k_gcol[grp] : C_MUTED, C_PANEL, 1u);

            uint16_t bc = (cm == 100u) ? C_AMBER : (on ? C_GREEN : C_DARK);
            md_gfx_fill_rect(g, (uint16_t)(sx + 8u), 57u, 36u, 11u, bc);
            md_gfx_draw_text(g, (uint16_t)(sx + 11u), 59u, (cm == 100u) ? "FULL" : (on ? "CHOP" : "DRY "),
                             on ? C_BG : C_MUTED, bc, 1u);

            /* Vertical CHOP send bar */
            md_gfx_draw_rect(g, (uint16_t)(sx + 11u), 72u, 30u, 74u, C_MUTED);
            md_gfx_fill_rect(g, (uint16_t)(sx + 12u), 73u, 28u, 72u, C_DARK);
            uint16_t fh = (uint16_t)(((uint32_t)cm * 70u) / 100u);
            if (fh > 0u) {
                md_gfx_fill_rect(g, (uint16_t)(sx + 13u), (uint16_t)(144u - fh), 26u, fh, k_gcol[grp]);
            }
            snprintf(buf, sizeof(buf), "%3u%%", (unsigned)cm);
            md_gfx_draw_text(g, (uint16_t)(sx + 11u), 150u, buf, on ? C_TXT : C_MUTED, C_PANEL, 1u);
            snprintf(buf, sizeof(buf), "K%u", (unsigned)(grp + 1u));
            md_gfx_draw_text(g, (uint16_t)(sx + 19u), 162u, buf, C_AMBER, C_PANEL, 1u);
        }

        /* Live 27-key CHOP status + Hyper Beat-Bot */
        md_gfx_fill_rect(g, 8u, 179u, 224u, 33u, C_PANEL);
        md_gfx_draw_rect(g, 8u, 179u, 224u, 33u, chop_hot ? C_AMBER : C_HDR);
        if (chop_hot) {
            snprintf(buf, sizeof(buf), "W:%s B:%s",
                     md_chop_white_name(ui->chop_white), md_chop_black_name(ui->chop_black));
            md_gfx_draw_text(g, 14u, 185u, buf, C_AMBER, C_PANEL, 1u);
        } else {
            md_gfx_draw_text(g, 14u, 185u, "HOLD ANY KEY: LIVE REMIX!", C_CYAN, C_PANEL, 1u);
        }
        md_gfx_draw_text(g, 14u, 198u, "HOLD REC:100%  TAP REC:STEPS", C_MUTED, C_PANEL, 1u);
        draw_beat_bot_mini(g, 204u, 186u, ui->anim_frame,
                           eng->mixer.peak[MD_TRK_BD],
                           eng->mixer.peak[MD_TRK_SD] + eng->mixer.peak[MD_TRK_CP],
                           eng->seq.running, chop_hot);
        ui->anim_dirty = false;
        footer = "K1:BD K2:SD K3:HAT K4:PRC";

    } else if (ui->page == MD_PAGE_MAIN) {
        uint8_t pat = eng->project.active_pattern % MD_MAX_PATTERNS;
        const md_part_t *pt = &eng->project.patterns[pat].parts[ui->edit_part & 1u];
        md_gfx_draw_text(g, 8u, 30u, "MAIN // GROOVE, STEPS & CAOS", C_ORANGE, C_BG, 1u);

        char vbuf[16];
        snprintf(vbuf, sizeof(vbuf), "%3u", (unsigned)eng->project.bpm);
        draw_param_bar(g, 52u, "K1 BPM", vbuf, ((int)eng->project.bpm - 40) * 100 / 200, false, C_CYAN);

        snprintf(vbuf, sizeof(vbuf), "%2u%%", (unsigned)eng->project.swing);
        draw_param_bar(g, 80u, "K2 SWG", vbuf, ((int)eng->project.swing - 50) * 100 / 25, false, C_AMBER);

        snprintf(vbuf, sizeof(vbuf), "%2u", (unsigned)pt->steps);
        draw_param_bar(g, 108u, "K3 STP", vbuf, ((int)pt->steps * 100) / 64, false, C_GREEN);

        snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)eng->project.chaos);
        draw_param_bar(g, 136u, "K4 CAO", vbuf, (int)eng->project.chaos, false, C_ORANGE);

        snprintf(buf, sizeof(buf), "AUTO-MIX:%s  BAR:%u/16 (%s)",
                 eng->project.auto_mix ? "ON " : "OFF",
                 (unsigned)(eng->seq.automix.bar + 1u),
                 md_automix_phase_short(eng->seq.automix.phase));
        md_gfx_draw_text(g, 8u, 168u, buf, eng->project.auto_mix ? C_AMBER : C_MUTED, C_BG, 1u);
        md_gfx_draw_text(g, 8u, 188u, "GLO TAP:AUTO-MIX  HOLD:NEW BEAT", C_CYAN, C_BG, 1u);
        footer = "K1:BPM K2:SWG K3:STP K4:CAO";

    } else if (ui->page == MD_PAGE_FX) {
        const md_fx_params_t *fx = &eng->project.fx;
        static const char *k_fmode[3] = { "OFF", "LPF", "HPF" };
        char vbuf[16];

        if (ui->fx_subpage == 4u) {
            /* FX 5/5: Auto-Bypass FX Mini-Mixer (0% = OFF, saves CPU!) */
            md_gfx_draw_text(g, 8u, 29u, "FX 5/5 MINI-MIXER (0%=OFF)", C_ORANGE, C_BG, 1u);
            const char *flbl[4] = { "FLT", "SAT", "DLY", "REV" };
            uint8_t fmix[4] = {
                (fx->filter_mode == 0u) ? 0u : fx->filter_mix,
                (fx->master_drive == 0u) ? 0u : fx->sat_mix,
                fx->delay_mix,
                fx->reverb_mix
            };
            uint16_t fcol[4] = { C_CYAN, C_ORANGE, C_AMBER, C_GREEN };
            for (uint8_t i = 0u; i < 4u; ++i) {
                uint16_t sx = (uint16_t)(8u + i * 58u);
                bool on = (fmix[i] > 0u);
                md_gfx_fill_rect(g, sx, 44u, 52u, 142u, C_PANEL);
                md_gfx_draw_rect(g, sx, 44u, 52u, 142u, on ? fcol[i] : C_MUTED);
                md_gfx_draw_text(g, (uint16_t)(sx + 14u), 48u, flbl[i], on ? fcol[i] : C_MUTED, C_PANEL, 1u);

                md_gfx_fill_rect(g, (uint16_t)(sx + 10u), 60u, 32u, 11u, on ? fcol[i] : C_DARK);
                md_gfx_draw_text(g, (uint16_t)(sx + 16u), 62u, on ? "ON " : "OFF",
                                 on ? C_BG : C_MUTED, on ? fcol[i] : C_DARK, 1u);

                md_gfx_draw_rect(g, (uint16_t)(sx + 11u), 76u, 30u, 78u, C_MUTED);
                md_gfx_fill_rect(g, (uint16_t)(sx + 12u), 77u, 28u, 76u, C_DARK);
                uint16_t fh = (uint16_t)(((uint32_t)fmix[i] * 74u) / 100u);
                if (fh > 0u) {
                    md_gfx_fill_rect(g, (uint16_t)(sx + 13u), (uint16_t)(152u - fh), 26u, fh, fcol[i]);
                }
                snprintf(buf, sizeof(buf), "%3u%%", (unsigned)fmix[i]);
                md_gfx_draw_text(g, (uint16_t)(sx + 11u), 159u, buf, on ? C_TXT : C_MUTED, C_PANEL, 1u);
                snprintf(buf, sizeof(buf), "K%u", (unsigned)(i + 1u));
                md_gfx_draw_text(g, (uint16_t)(sx + 19u), 172u, buf, C_AMBER, C_PANEL, 1u);
            }
            md_gfx_draw_text(g, 8u, 195u, "SEL/FX:PAGE 1-5  KEYS:CHOP", C_MUTED, C_BG, 1u);
            footer = "K1:FLT K2:SAT K3:DLY K4:REV";
        } else if (ui->fx_subpage == 0u) {
            uint8_t emix = (fx->filter_mode == 0u) ? 0u : fx->filter_mix;
            snprintf(buf, sizeof(buf), "FX 1/5 FILTER [%s]", k_fmode[fx->filter_mode % 3u]);
            md_gfx_draw_text(g, 8u, 30u, buf, C_CYAN, C_BG, 1u);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->filter_cutoff);
            draw_param_bar(g, 54u,  "K1 CUT", vbuf, (int)fx->filter_cutoff, false, C_CYAN);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->filter_reso);
            draw_param_bar(g, 80u,  "K2 RES", vbuf, (int)fx->filter_reso * 100 / 85, false, C_AMBER);
            snprintf(vbuf, sizeof(vbuf), "%s%d", (fx->wave_attack > 0 ? "+" : ""), (int)fx->wave_attack);
            draw_param_bar(g, 106u, "K3 ATK", vbuf, (int)fx->wave_attack + 50, true, C_GREEN);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)emix);
            draw_param_bar(g, 132u, "K4 MIX", vbuf, (int)emix, false, emix ? C_ORANGE : C_MUTED);
            md_gfx_draw_text(g, 8u, 166u, "PRE:OFF/LPF/HPF  SEL:FX 1-5", C_AMBER, C_BG, 1u);
            md_gfx_draw_text(g, 8u, 186u, "27 KEYS: LIVE CHOP REMIX!", C_MUTED, C_BG, 1u);
            footer = "K1:CUT K2:RES K3:ATK K4:MIX";
        } else if (ui->fx_subpage == 1u) {
            uint8_t emix = (fx->master_drive == 0u) ? 0u : fx->sat_mix;
            md_gfx_draw_text(g, 8u, 30u, "FX 2/5 SATURATION & PUNCH", C_ORANGE, C_BG, 1u);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->master_drive);
            draw_param_bar(g, 54u,  "K1 DRV", vbuf, (int)fx->master_drive, false, C_ORANGE);
            snprintf(vbuf, sizeof(vbuf), "%s%d", (fx->wave_sustain > 0 ? "+" : ""), (int)fx->wave_sustain);
            draw_param_bar(g, 80u,  "K2 SUS", vbuf, (int)fx->wave_sustain + 50, true, C_CYAN);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->accent_level);
            draw_param_bar(g, 106u, "K3 ACC", vbuf, (int)fx->accent_level, false, C_AMBER);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)emix);
            draw_param_bar(g, 132u, "K4 MIX", vbuf, (int)emix, false, emix ? C_GREEN : C_MUTED);
            md_gfx_draw_text(g, 8u, 166u, "0% MIX = AUTO-BYPASS (0 CPU)", C_CYAN, C_BG, 1u);
            footer = "K1:DRV K2:SUS K3:ACC K4:MIX";
        } else if (ui->fx_subpage == 2u) {
            md_gfx_draw_text(g, 8u, 30u, "FX 3/5 TEMPO SYNC DELAY", C_AMBER, C_BG, 1u);
            snprintf(vbuf, sizeof(vbuf), "%s", k_dly_divs[fx->delay_div % 5u]);
            draw_param_bar(g, 54u,  "K1 DIV", vbuf, ((int)(fx->delay_div % 5u) * 100) / 4, false, C_AMBER);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->delay_fb);
            draw_param_bar(g, 80u,  "K2 FB ", vbuf, (int)fx->delay_fb * 100 / 90, false, C_ORANGE);
            snprintf(vbuf, sizeof(vbuf), "T%u", (unsigned)(fx->scatter_type + 1u));
            draw_param_bar(g, 106u, "K3 SCT", vbuf, ((int)fx->scatter_type * 100) / 7, false, C_CYAN);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->delay_mix);
            draw_param_bar(g, 132u, "K4 MIX", vbuf, (int)fx->delay_mix, false, fx->delay_mix ? C_GREEN : C_MUTED);
            md_gfx_draw_text(g, 8u, 166u, "0% MIX = AUTO-BYPASS (0 CPU)", C_CYAN, C_BG, 1u);
            footer = "K1:DIV K2:FB K3:SCT K4:MIX";
        } else {
            md_gfx_draw_text(g, 8u, 30u, "FX 4/5 FDN HALL REVERB", C_GREEN, C_BG, 1u);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->reverb_decay);
            draw_param_bar(g, 54u,  "K1 DEC", vbuf, ((int)fx->reverb_decay - 20) * 100 / 70, false, C_GREEN);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->scatter_depth);
            draw_param_bar(g, 80u,  "K2 DEP", vbuf, (int)fx->scatter_depth, false, C_CYAN);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)vp->send_reverb);
            draw_param_bar(g, 106u, "K3 SND", vbuf, (int)vp->send_reverb, false, C_AMBER);
            snprintf(vbuf, sizeof(vbuf), "%3u%%", (unsigned)fx->reverb_mix);
            draw_param_bar(g, 132u, "K4 MIX", vbuf, (int)fx->reverb_mix, false, fx->reverb_mix ? C_ORANGE : C_MUTED);
            md_gfx_draw_text(g, 8u, 166u, "SEL/FX:NEXT -> FX 5/5 MIXER", C_AMBER, C_BG, 1u);
            footer = "K1:DEC K2:DEP K3:SND K4:MIX";
        }

    } else if (ui->page == MD_PAGE_PERF) {
        md_gfx_draw_text(g, 8u, 30u, "PERF // REPEAT, SCATTER, GEN", C_ORANGE, C_BG, 1u);
        snprintf(buf, sizeof(buf), "SCATTER T%u  DEPTH:%u%% %s",
                 (unsigned)(eng->project.fx.scatter_type + 1u),
                 (unsigned)eng->project.fx.scatter_depth,
                 eng->seq.scatter_held ? "[ON]" : "");
        md_gfx_draw_text(g, 8u, 48u, buf, C_CYAN, C_BG, 1u);

        snprintf(buf, sizeof(buf), "SCALE:%s  SWING:%u%%",
                 k_scales[eng->project.patterns[eng->project.active_pattern % MD_MAX_PATTERNS].parts[0].scale % MD_SCALE_COUNT],
                 (unsigned)eng->project.swing);
        md_gfx_draw_text(g, 8u, 64u, buf, C_GREEN, C_BG, 1u);

        snprintf(buf, sizeof(buf), "RAND DENSITY:%3u%%", (unsigned)ui->rand_density_pct);
        md_gfx_draw_text(g, 8u, 82u, buf, C_AMBER, C_BG, 1u);
        md_gfx_draw_rect(g, 120u, 81u, 104u, 9u, C_AMBER);
        md_gfx_fill_rect(g, 122u, 83u, (uint16_t)ui->rand_density_pct, 5u, C_ORANGE);

        snprintf(buf, sizeof(buf), "KIT(PRE): %s", md_kit_name(eng->project.active_kit));
        md_gfx_draw_text(g, 8u, 100u, buf, C_TXT, C_BG, 1u);

        md_gfx_fill_rect(g, 6u, 118u, 228u, 92u, C_PANEL);
        md_gfx_draw_rect(g, 6u, 118u, 228u, 92u, C_HDR);
        md_gfx_draw_text(g, 12u, 125u, "K1-4:  NOTE REPEAT 1/2/4/8", C_TXT, C_PANEL, 1u);
        md_gfx_draw_text(g, 12u, 141u, "K5-8:  STEP REPEAT 1/2/4/8", C_AMBER, C_PANEL, 1u);
        md_gfx_draw_text(g, 12u, 157u, "K9:SCT K10:FIL K11:QR K12:RCL", C_CYAN, C_PANEL, 1u);
        md_gfx_draw_text(g, 12u, 175u, "HOLD SEQ: NEW RANDOM TRACK", C_GREEN, C_PANEL, 1u);
        md_gfx_draw_text(g, 12u, 191u, "HOLD ARP: PATTERN VARIATION", C_ORANGE, C_PANEL, 1u);
        footer = "K1:SCT K2:DEP K3:SWG K4:DENS";

    } else if (ui->page == MD_PAGE_LIVE) {
        for (unsigned s = 0u; s < 4u; ++s) {
            uint16_t x = (uint16_t)(2u + s * 60u);
            uint16_t col = (s == ui->live_slot) ? C_CYAN : C_MUTED;
            md_gfx_fill_rect(g, x, 26u, 58u, 174u, C_PANEL);
            md_gfx_draw_rect(g, x, 26u, 58u, 174u, col);
            snprintf(buf, sizeof(buf), "CHAIN%u", s + 1u);
            md_gfx_draw_text(g, (uint16_t)(x + 4u), 29u, buf, col, C_PANEL, 1u);
            for (unsigned r = 0u; r < 5u; ++r) {
                uint16_t y = (uint16_t)(46u + r * 23u);
                uint16_t rc = (r == ui->live_row) ? C_ORANGE : C_MUTED;
                md_gfx_draw_text(g, (uint16_t)(x + 4u), (uint16_t)(y + 2u), k_live_rows[r], rc, C_PANEL, 1u);
                md_gfx_draw_rect(g, (uint16_t)(x + 4u), (uint16_t)(y + 12u), 50u, 6u, rc);
            }
            bool solo = (ui->live_solo & (1u << s)) != 0u;
            bool mute = (ui->live_mute & (1u << s)) != 0u;
            md_gfx_fill_rect(g, (uint16_t)(x + 2u), 170u, 54u, 12u, solo ? C_GREEN : C_BG);
            md_gfx_draw_text(g, (uint16_t)(x + 8u), 172u, "SOLO", solo ? C_BG : C_TXT, solo ? C_GREEN : C_BG, 1u);
            md_gfx_fill_rect(g, (uint16_t)(x + 2u), 185u, 54u, 12u, mute ? C_RED : C_BG);
            md_gfx_draw_text(g, (uint16_t)(x + 8u), 187u, "MUTE", C_TXT, mute ? C_RED : C_BG, 1u);
        }
        md_gfx_draw_text(g, 8u, 205u, "AUTO SAVE ASSIGN: STOP + 2S", C_AMBER, C_BG, 1u);
        footer = "K1-4:EDIT  OCT:CHN  1/3:ROW";

    } else if (ui->page == MD_PAGE_SONG) {
        static const char *k_pmodes[3] = { "A", "B", "A->B" };
        md_gfx_draw_text(g, 10u, 34u, "SONG CHAIN / PATTERNS", C_ORANGE, C_BG, 1u);
        snprintf(buf, sizeof(buf), "PAT: %s", md_pattern_preset_name(eng->project.active_pattern));
        md_gfx_draw_text(g, 10u, 60u, buf, C_GREEN, C_BG, 1u);
        snprintf(buf, sizeof(buf), "PART MODE: %s", k_pmodes[eng->project.part_mode % 3u]);
        md_gfx_draw_text(g, 10u, 82u, buf, C_AMBER, C_BG, 1u);
        snprintf(buf, sizeof(buf), "SONG MODE: %s (LEN %u)", eng->project.song_mode ? "ON" : "OFF", (unsigned)eng->project.song_len);
        md_gfx_draw_text(g, 10u, 104u, buf, C_CYAN, C_BG, 1u);
        footer = "K1:PAT K2:MOD K3:LEN K4:SNG";

    } else if (ui->page == MD_PAGE_GLOBAL) {
        static const char *k_clk[4] = { "INT", "OUT USB", "IN USB", "IN TRS" };
        md_gfx_draw_text(g, 8u, 32u, "GLOBAL // MIDI & DIAG", C_ORANGE, C_BG, 1u);
        snprintf(buf, sizeof(buf), "K1 CLK:%s  K2 CH:%u",
                 k_clk[eng->project.midi_clock_mode & 3u], (unsigned)(eng->project.midi_channel + 1u));
        md_gfx_draw_text(g, 8u, 52u, buf, C_GREEN, C_BG, 1u);
        snprintf(buf, sizeof(buf), "MIDI RX:%u TX:%u DRP:%u",
                 (unsigned)eng->midi_rx.rx_msgs, (unsigned)eng->midi_tx_bytes, (unsigned)eng->midi_tx_drops);
        md_gfx_draw_text(g, 8u, 70u, buf, C_TXT, C_BG, 1u);
        footer = "K1:CLK K2:CH K3:KIT GLO:LEN";

    } else if (ui->page == MD_PAGE_ABOUT) {
        md_gfx_draw_text(g, 30u, 34u, "MOONDRUM V" MD_VERSION_STRING, C_ORANGE, C_BG, 2u);
        md_gfx_draw_text(g, 28u, 68u, MD_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
        md_gfx_draw_text(g, 34u, 88u, "FM-1_703 // GPL-3.0", C_AMBER, C_BG, 1u);
        md_gfx_draw_text(g, 18u, 118u, "ZERO SAMPLES / 100% C11", C_GREEN, C_BG, 1u);
        md_gfx_draw_text(g, 18u, 146u, "AUDIOTECH.PROJETOPRIMATA.COM", C_TXT, C_BG, 1u);
        footer = "HOME:MIX  SEQ:STEPS  GLO:LEN";
    }

    draw_footer(g, ui, footer);

    if (ui->toast_ms > 0u) {
        md_gfx_fill_rect(g, 12u, 214u, 216u, 20u, C_ORANGE);
        md_gfx_draw_rect(g, 12u, 214u, 216u, 20u, C_TXT);
        md_gfx_draw_text(g, 20u, 221u, ui->toast_msg, C_BG, C_ORANGE, 1u);
    }

    if (ui->hold_overlay_visible) {
        draw_hold_ring_modal(g, ui);
    }

    draw_hold_bar(ui, true);
    ui->needs_full_redraw = false;
}
