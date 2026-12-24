#include "md/model.h"
#include <string.h>

static const char *k_kit_names[MD_NUM_KITS] = {
    "808 CLASSIC", "909 PUNCH", "HYBRID CLUB"
};

static const char *k_style_names[MD_STYLE_COUNT] = {
    "ACID HSE", "PROG HSE", "HIPHOP", "BOOM BAP",
    "LOFI", "TRANCE", "TECHNO", "DNB/JNGL"
};

static const char *k_pat_names[MD_MAX_PATTERNS] = {
    "01:ELECTRO", "02:ACID HOUSE", "03:TECHNO", "04:MIAMI BASS",
    "05:DUB 1DROP", "06:BOOM BAP", "07:BREAKBEAT", "08:BR HYBRID"
};

static const char *k_trk_prim[MD_NUM_TRACKS] = {
    "BD", "SD", "LT", "MT", "HT", "RS", "CP", "CH", "OH", "CY", "CB"
};
static const char *k_trk_alt[MD_NUM_TRACKS] = {
    "BD", "SD", "LC", "MC", "HC", "RM", "CP", "CH", "OH", "RD", "CR"
};

const char *md_kit_name(uint8_t kit_id) { return k_kit_names[kit_id % MD_NUM_KITS]; }
const char *md_style_name(uint8_t style_id) { return k_style_names[style_id % MD_STYLE_COUNT]; }
const char *md_pattern_preset_name(uint8_t pat_idx) { return k_pat_names[pat_idx % MD_MAX_PATTERNS]; }
const char *md_track_name(uint8_t trk, bool alt)
{
    uint8_t i = trk % MD_NUM_TRACKS;
    return alt ? k_trk_alt[i] : k_trk_prim[i];
}

void md_project_apply_kit(md_project_t *proj, uint8_t kit_id)
{
    if (!proj) return;
    kit_id %= MD_NUM_KITS;
    proj->active_kit = kit_id;
    static const uint8_t k_lvl[MD_NUM_TRACKS]  = { 90, 74, 62, 60, 58, 52, 68, 46, 50, 52, 46 };
    static const int8_t  k_pan[MD_NUM_TRACKS]  = {  0,  4,-26,  0, 26,-16,  8,-18, 18, 28,-22 };
    static const uint8_t k_dec[MD_NUM_TRACKS]  = { 68, 52, 58, 54, 48, 30, 56, 26, 66, 78, 44 };
    static const uint8_t k_tone[MD_NUM_TRACKS] = { 55, 62, 50, 52, 55, 65, 60, 58, 60, 62, 55 };

    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
        md_voice_params_t *v = &proj->voices[i];
        v->level = k_lvl[i];
        v->pan = k_pan[i];
        v->tune = 0;
        v->decay = k_dec[i];
        v->tone = k_tone[i];
        v->alt_voice = (i == MD_TRK_CY || i == MD_TRK_CB) ? 1u : 0u; /* Ride + Crash active by default */
        v->warm = (i == MD_TRK_BD || i == MD_TRK_SD) ? 24u : 12u;
        v->preset_idx = 0u;
        v->send_delay = (i == MD_TRK_CP || i == MD_TRK_RS || i == MD_TRK_CB) ? 24u : 0u;
        v->send_reverb = (i == MD_TRK_SD || i == MD_TRK_CP || i == MD_TRK_CY) ? 22u : 0u;
        v->wave_bus = (i == MD_TRK_BD || i == MD_TRK_SD || i == MD_TRK_CP) ? 1u : 0u;
        if (kit_id == 0u) {
            v->character = MD_CHAR_808;
            if (i == MD_TRK_BD) { v->decay = 78u; v->tone = 42u; }
        } else if (kit_id == 1u) {
            v->character = MD_CHAR_909;
            if (i == MD_TRK_BD) { v->decay = 52u; v->tone = 74u; }
            if (i == MD_TRK_CY) v->alt_voice = 1u; /* 909 Ride default */
        } else {
            /* Hybrid Club: 808 sub BD + 909 punchy SD/hats/ride + hybrid percussion */
            v->character = (i == MD_TRK_BD || i == MD_TRK_CB || i == MD_TRK_LT)
                           ? MD_CHAR_808
                           : ((i == MD_TRK_SD || i == MD_TRK_CH || i == MD_TRK_OH || i == MD_TRK_CY)
                              ? MD_CHAR_909 : MD_CHAR_HYBRID);
            if (i == MD_TRK_CY) v->alt_voice = 1u;
        }
    }
}

static void put_hits(md_part_t *pt, uint8_t trk, const char *pat, uint8_t base_vel, uint8_t extra_flags)
{
    for (uint8_t s = 0u; s < 16u && pat[s]; ++s) {
        char c = pat[s];
        if (c == '.') continue;
        uint8_t v = base_vel;
        uint8_t f = extra_flags;
        uint8_t r = 1u;
        if (c == 'X') { v = 127u; f |= MD_STEP_ACCENT; }
        else if (c == 'x') { v = base_vel; }
        else if (c == 'o') { v = (uint8_t)(base_vel * 2u / 3u); }
        else if (c == 'f') { v = base_vel; f |= MD_STEP_FLAM; }
        else if (c == '2') { v = base_vel; r = 2u; }
        else if (c == '4') { v = base_vel; r = 4u; }
        pt->grid[trk][s] = md_make_step(v, f, r, 100u, 0u);
    }
}

static void init_part_empty(md_part_t *pt, uint8_t steps)
{
    memset(pt, 0, sizeof(*pt));
    pt->steps = steps;
    pt->scale = MD_SCALE_1_16;
    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) pt->track_len[i] = steps;
}

static void seed_8_grooves(md_project_t *proj)
{
    /* 0: Electro (126 BPM) */
    {
        md_part_t *a = &proj->patterns[0].parts[0], *b = &proj->patterns[0].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X.....x...x.....", 112, 0);
        put_hits(a, MD_TRK_SD, "....X.......X...", 110, 0);
        put_hits(a, MD_TRK_CP, "....x.......x..o", 96, MD_STEP_SEND_REV);
        put_hits(a, MD_TRK_CH, "x.x.x.x.x.x.x.x.", 84, 0);
        put_hits(a, MD_TRK_OH, "..o.......o.....", 90, 0);
        put_hits(a, MD_TRK_CB, "..x..o..x..o..x.", 86, MD_STEP_SEND_DLY);
        *b = *a;
        put_hits(b, MD_TRK_BD, "X.....x...x..o..", 112, 0);
        put_hits(b, MD_TRK_LT, "............x.x.", 96, 0);
        put_hits(b, MD_TRK_MT, "..........x.....", 92, 0);
        put_hits(b, MD_TRK_SD, "....X.......X.2.", 110, 0);
    }
    /* 1: Acid House (128 BPM) */
    {
        md_part_t *a = &proj->patterns[1].parts[0], *b = &proj->patterns[1].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X...X...X...X...", 120, 0);
        put_hits(a, MD_TRK_CP, "....X.......X...", 105, MD_STEP_SEND_REV);
        put_hits(a, MD_TRK_CH, "x.o.x.o.x.o.x.o.", 82, 0);
        put_hits(a, MD_TRK_OH, "..X...X...X...X.", 94, 0);
        put_hits(a, MD_TRK_RS, "...o.......o....", 88, MD_STEP_SEND_DLY);
        *b = *a;
        put_hits(b, MD_TRK_CY, "X...............", 86, MD_STEP_SEND_REV);
        put_hits(b, MD_TRK_SD, ".............o2.", 98, 0);
        put_hits(b, MD_TRK_HT, "..........x..o..", 90, 0);
    }
    /* 2: Techno (136 BPM) */
    {
        md_part_t *a = &proj->patterns[2].parts[0], *b = &proj->patterns[2].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X...X...X...X...", 124, 0);
        put_hits(a, MD_TRK_CH, "xoxXxoxXxoxXxoxX", 88, 0);
        put_hits(a, MD_TRK_OH, "..x...x...x...x.", 96, 0);
        put_hits(a, MD_TRK_CP, "....x.......x...", 92, MD_STEP_SEND_DLY | MD_STEP_SEND_REV);
        put_hits(a, MD_TRK_CY, "..o...o...o...o.", 72, 0);
        *b = *a;
        put_hits(b, MD_TRK_BD, "X...X...X...X.o.", 124, 0);
        put_hits(b, MD_TRK_LT, "...o......o...o.", 94, 0);
        put_hits(b, MD_TRK_RS, ".o....x...o....x", 92, MD_STEP_SEND_DLY);
    }
    /* 3: Miami Bass (130 BPM) */
    {
        md_part_t *a = &proj->patterns[3].parts[0], *b = &proj->patterns[3].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X..x..X...X..o..", 124, 0);
        put_hits(a, MD_TRK_SD, "....X.......X...", 108, 0);
        put_hits(a, MD_TRK_CP, "....x.......x...", 104, 0);
        put_hits(a, MD_TRK_CH, "xxxxxxxxxxxxxxxx", 78, 0);
        put_hits(a, MD_TRK_CB, "x..x..x.x..x..x.", 92, 0);
        *b = *a;
        put_hits(b, MD_TRK_CH, "xxxx2xxx4xxx2xxx", 84, 0);
        put_hits(b, MD_TRK_OH, "..............X.", 94, 0);
    }
    /* 4: Dub One Drop (76 BPM) */
    {
        md_part_t *a = &proj->patterns[4].parts[0], *b = &proj->patterns[4].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "........X.......", 118, 0);
        put_hits(a, MD_TRK_RS, "........X.......", 112, MD_STEP_SEND_DLY | MD_STEP_SEND_REV);
        put_hits(a, MD_TRK_CH, "x.o.x.o.x.o.x.o.", 76, 0);
        put_hits(a, MD_TRK_OH, "......o.......o.", 78, 0);
        put_hits(a, MD_TRK_HT, "..o.......o.....", 82, MD_STEP_SEND_DLY);
        *b = *a;
        put_hits(b, MD_TRK_SD, "............f...", 104, MD_STEP_SEND_DLY | MD_STEP_SEND_REV);
        put_hits(b, MD_TRK_MT, "..............x.", 88, MD_STEP_SEND_DLY);
    }
    /* 5: Boom Bap (90 BPM) */
    {
        md_part_t *a = &proj->patterns[5].parts[0], *b = &proj->patterns[5].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X..o...o..X.....", 118, 0);
        put_hits(a, MD_TRK_SD, "....X.......X..o", 114, MD_STEP_SEND_REV);
        put_hits(a, MD_TRK_CH, "x.x.x.x.x.x.x.x.", 80, 0);
        put_hits(a, MD_TRK_OH, "..............o.", 82, 0);
        *b = *a;
        put_hits(b, MD_TRK_BD, "X..o...o.oX..o..", 118, 0);
        put_hits(b, MD_TRK_SD, "....X..o....f...", 114, MD_STEP_SEND_REV);
    }
    /* 6: Breakbeat (132 BPM) */
    {
        md_part_t *a = &proj->patterns[6].parts[0], *b = &proj->patterns[6].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X.........X.....", 120, 0);
        put_hits(a, MD_TRK_SD, "....X..o.o..X..o", 112, 0);
        put_hits(a, MD_TRK_CH, "x.x.x.x.x.x.x.x.", 86, 0);
        put_hits(a, MD_TRK_OH, "..o.......o.....", 88, 0);
        put_hits(a, MD_TRK_CY, "X...............", 74, 0);
        *b = *a;
        put_hits(b, MD_TRK_SD, "....X..o.o..X.2.", 112, 0);
        put_hits(b, MD_TRK_CP, "....x.......x...", 92, MD_STEP_SEND_REV);
    }
    /* 7: BR Hybrid (124 BPM — syncopated surdo/agogo-inspired hybrid rhythm) */
    {
        md_part_t *a = &proj->patterns[7].parts[0], *b = &proj->patterns[7].parts[1];
        init_part_empty(a, 16u);
        put_hits(a, MD_TRK_BD, "X..o..x.X..o..x.", 118, 0);
        put_hits(a, MD_TRK_LT, "....X.......X...", 108, 0);
        put_hits(a, MD_TRK_RS, "x..x..x...x..x..", 96, MD_STEP_SEND_DLY);
        put_hits(a, MD_TRK_CB, "..x..x..x..x..x.", 92, 0);
        put_hits(a, MD_TRK_CH, "xoxoxoxoxoxoxoxo", 74, 0);
        *b = *a;
        put_hits(b, MD_TRK_HT, "..o...x...o...x.", 94, 0);
        put_hits(b, MD_TRK_MT, "....o.......x.x.", 94, 0);
        put_hits(b, MD_TRK_CP, "....X.......X...", 98, MD_STEP_SEND_REV);
    }
}

void md_project_init_defaults(md_project_t *proj)
{
    if (!proj) return;
    memset(proj, 0, sizeof(*proj));
    proj->magic = MD_SAVE_MAGIC;
    proj->format_version = MD_FORMAT_VERSION;
    proj->bpm = 128u;
    proj->swing = 54u;
    proj->active_pattern = 1u; /* Acid House groove ready on boot */
    proj->part_mode = MD_PART_A; /* Direct 1-to-1 editing on live loop */
    proj->midi_clock_mode = 0u;
    proj->midi_channel = 9u; /* MIDI channel 10 (0-based 9) */
    proj->live_groups[0] = MD_LIVE_CHAIN0_DEFAULT;
    proj->live_groups[1] = MD_LIVE_CHAIN1_DEFAULT;
    proj->live_groups[2] = MD_LIVE_CHAIN2_DEFAULT;
    proj->live_groups[3] = MD_LIVE_CHAIN3_DEFAULT;
    proj->chop_mix[0] = 100u;
    proj->chop_mix[1] = 100u;
    proj->chop_mix[2] = 100u;
    proj->chop_mix[3] = 100u;
    proj->chaos = 50u;
    proj->auto_mix = 0u;
    proj->style = MD_STYLE_ACID_HOUSE;
    proj->crazy_hats = 45u;
    proj->crazy_kicks = 35u;
    proj->density = 65u;

    md_project_apply_kit(proj, 2u); /* Hybrid Club default */

    proj->fx.accent_level = 65u;
    proj->fx.delay_div = 2u; /* 1/8 */
    proj->fx.delay_fb = 38u;
    proj->fx.delay_mix = 28u;
    proj->fx.reverb_decay = 58u;
    proj->fx.reverb_mix = 24u;
    proj->fx.wave_attack = 12;
    proj->fx.wave_sustain = 0;
    proj->fx.filter_mode = 0u; /* OFF */
    proj->fx.filter_cutoff = 72u;
    proj->fx.filter_reso = 25u;
    proj->fx.filter_mix = 100u;
    proj->fx.scatter_type = 0u;
    proj->fx.scatter_depth = 65u;
    proj->fx.master_drive = 22u;
    proj->fx.sat_mix = 100u;

    seed_8_grooves(proj);
    /* Default active loop length = 8 steps (MONO: 8->4, POLY: 8->16->32) */
    for (uint8_t p = 0u; p < MD_MAX_PATTERNS; ++p) {
        for (uint8_t pt = 0u; pt < 2u; ++pt) {
            proj->patterns[p].parts[pt].steps = 8u;
            for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
                proj->patterns[p].parts[pt].track_len[t] = 8u;
            }
        }
    }
    proj->song_len = 4u;
    proj->song[0] = (md_song_entry_t){ 0u, MD_PART_AB, 2u };
    proj->song[1] = (md_song_entry_t){ 1u, MD_PART_AB, 2u };
    proj->song[2] = (md_song_entry_t){ 2u, MD_PART_AB, 2u };
    proj->song[3] = (md_song_entry_t){ 7u, MD_PART_AB, 2u };
}

void md_part_rotate(md_part_t *part, uint8_t trk, int dir)
{
    if (!part || trk >= MD_NUM_TRACKS || dir == 0) return;
    uint8_t len = part->track_len[trk];
    if (len < 2u || len > MD_MAX_STEPS) len = 16u;
    if (dir > 0) {
        md_step_t last = part->grid[trk][len - 1u];
        for (uint8_t i = len - 1u; i > 0u; --i) part->grid[trk][i] = part->grid[trk][i - 1u];
        part->grid[trk][0] = last;
    } else {
        md_step_t first = part->grid[trk][0];
        for (uint8_t i = 0u; i + 1u < len; ++i) part->grid[trk][i] = part->grid[trk][i + 1u];
        part->grid[trk][len - 1u] = first;
    }
}

void md_part_copy(md_part_t *dst, const md_part_t *src)
{
    if (!dst || !src) return;
    *dst = *src;
}

void md_part_double(md_part_t *part)
{
    if (!part || part->steps > 32u) return;
    uint8_t old_len = (part->steps >= 1u) ? part->steps : 16u;
    uint8_t new_len = (uint8_t)(old_len * 2u);
    if (new_len > MD_MAX_STEPS) new_len = MD_MAX_STEPS;
    for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
        for (uint8_t s = 0u; s < old_len && (uint32_t)old_len + s < MD_MAX_STEPS; ++s) {
            part->grid[t][old_len + s] = part->grid[t][s];
        }
        if (part->track_len[t] == old_len) part->track_len[t] = new_len;
    }
    part->steps = new_len;
}

void md_part_clear(md_part_t *part, uint8_t trk_or_255_all)
{
    if (!part) return;
    if (trk_or_255_all == 255u) {
        memset(part->grid, 0, sizeof(part->grid));
    } else if (trk_or_255_all < MD_NUM_TRACKS) {
        memset(part->grid[trk_or_255_all], 0, sizeof(part->grid[trk_or_255_all]));
    }
}
