/* MOONACID v2.0 — Live Acid Harmony Analyzer, CAOS Generator & Authentic 16-Bar Acid DJ AUTO-MIX
 * Styles: ACID HOUSE (126), TECHNO 909 (134), DETROIT (128), RAVE 92 (140), ELECTRO 808 (124), HYPNO MIN (130)
 * Acid Melodic DNA: 3-5 anchor notes with +12 octave jumps, off-beat accents, ~60ms slides,
 * call-and-response between ACID A & ACID B, polymetric Acid lengths, live harmony lock! */
#include "mna/gen.h"
#include "mna/voices.h"
#include "mna_dsp_math.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MNA_SCALE_COUNT] = {
    "MIN", "PHR", "DOR", "MAJ", "PNT", "HJZ"
};

static const char *k_style_names[MNA_STYLE_COUNT] = {
    "ACID HOUSE", "TECHNO 909", "DETROIT", "RAVE 92", "ELECTRO808", "HYPNO MIN"
};

/* Pitch-class bitmasks (bit 0 = root .. bit 11 = maj7) */
static const uint16_t k_scale_masks[MNA_SCALE_COUNT] = {
    0x0AD5u, /* MINOR:    0, 2, 3, 5, 7, 8, 10 */
    0x05ADu, /* PHRYGIAN: 0, 1, 3, 5, 7, 8, 10 */
    0x0AD5u ^ (1u << 8) ^ (1u << 9), /* DORIAN: 0, 2, 3, 5, 7, 9, 10 */
    0x0AB5u, /* MAJOR:    0, 2, 4, 5, 7, 9, 11 */
    0x04A9u, /* PENTA:    0, 3, 5, 7, 10 */
    0x05B3u  /* HIJAZ:    0, 1, 4, 5, 7, 8, 10 */
};

static const uint8_t k_scale_lens[MNA_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 5u, 7u };
static const uint8_t k_scale_deg[MNA_SCALE_COUNT][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 3, 5, 7, 10, 0, 0 },
    { 0, 1, 4, 5, 7, 8, 10 }
};

const char *mna_note_name_pc(uint8_t pc)    { return k_note_pc[pc % 12u]; }
const char *mna_scale_short(uint8_t scale)  { return k_scale_short[scale % MNA_SCALE_COUNT]; }
const char *mna_style_name(uint8_t style)   { return k_style_names[style % MNA_STYLE_COUNT]; }

bool mna_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MNA_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mna_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mna_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mna_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mna_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

static bool euclid_hit(uint8_t step, uint8_t k, uint8_t n, uint8_t rot)
{
    if (n == 0u || k == 0u) return false;
    if (k >= n) return true;
    uint8_t s = (uint8_t)((step + rot) % n);
    uint32_t a = ((uint32_t)s * (uint32_t)k) / (uint32_t)n;
    uint32_t b = ((uint32_t)(s + 1u) * (uint32_t)k) / (uint32_t)n;
    return b > a;
}

/* ==================== LIVE ACID HARMONY ANALYZER ==================== */

void mna_analyze_harmony(const mna_project_t *proj, mna_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mna_scene_t *sc = &proj->scenes[proj->active_scene % MNA_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t alen = proj->tracks[MNA_TRK_ACID_A].length;
    uint8_t blen = proj->tracks[MNA_TRK_ACID_B].length;
    uint8_t rlen = proj->tracks[MNA_TRK_RAVE_HI].length;
    if (alen == 0u) alen = 16u;
    if (blen == 0u) blen = 16u;
    if (rlen == 0u) rlen = 16u;

    for (uint8_t s = 0u; s < MNA_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mna_mel_step_t *as = &sc->acid_a[s % alen];
        if ((as->flags & MNA_STEP_GATE) && as->note > 0u) {
            uint8_t pc = (uint8_t)(as->note % 12u);
            uint32_t w = beat_w * ((as->flags & MNA_STEP_ACCENT) ? 5u : 4u);
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mna_mel_step_t *bs = &sc->acid_b[s % blen];
        if ((bs->flags & MNA_STEP_GATE) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mna_mel_step_t *rs = &sc->rave_hi[s % rlen];
        if ((rs->flags & MNA_STEP_GATE) && rs->note > 0u) {
            uint8_t pc = (uint8_t)(rs->note % 12u);
            uint32_t w = beat_w * 2u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale   = proj->scale % MNA_SCALE_COUNT;
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = out_ctx->root_pc;
            out_ctx->bar_qual[b]  = 0u;
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MNA_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MNA_SCALE_COUNT; ++sc_id) {
            uint16_t mask = k_scale_masks[sc_id];
            int32_t score = 0;
            for (uint8_t pc = 0u; pc < 12u; ++pc) {
                uint8_t rel = (uint8_t)((pc + 12u - r) % 12u);
                if (mask & (1u << rel)) {
                    int32_t mult = (rel == 0u) ? 5 : ((rel == 7u) ? 4 : ((rel == 3u || rel == 4u) ? 3 : 2));
                    score += (int32_t)pc_hist[pc] * mult;
                } else {
                    score -= (int32_t)pc_hist[pc] * 4;
                }
            }
            if (sc_id < 3u) score += (int32_t)(total_w / 6u);
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MNA_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) {
                best_score = score;
                best_root = r;
                best_scale = sc_id;
            }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale   = best_scale;
    out_ctx->confidence = (uint8_t)mna_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) {
                max_w = bar_hist[b][pc];
                broot = pc;
            }
        }
        if (max_w == 0u) broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        out_ctx->bar_roots[b] = broot;
        bool has_M3 = mna_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        out_ctx->bar_qual[b] = has_M3 ? 1u : 0u;
    }
}

/* ==================== ACID PATTERN GENERATORS PER TRACK ==================== */

static void build_drums_pattern(mna_scene_t *sc, mna_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t euclid_k   = (uint8_t)(5u + (mna_rng_next(rng) % 5u));
    uint8_t euclid_rot = (uint8_t)(mna_rng_next(rng) % 8u);

    for (uint8_t s = 0u; s < MNA_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask = 0u;
        uint8_t acc  = 0u;
        uint8_t vel  = 100u;

        switch (style) {
        case MNA_STYLE_ACID_HOUSE:
            /* Iconic Chicago Acid House: 4x4 kick, clap 5/13, offbeat open hat, groovy CH */
            if ((p & 3u) == 0u) { mask |= MNA_DRUM_BIT_KICK; if (p == 0u) acc |= MNA_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MNA_DRUM_BIT_CLAP; acc |= MNA_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MNA_DRUM_BIT_OH; acc |= MNA_DRUM_BIT_OH; }
            else if ((p & 1u) == 1u && mna_rng_unif(rng) < 0.55f + 0.30f * c) mask |= MNA_DRUM_BIT_CH;
            if (p == 14u && (bar & 1u)) mask |= MNA_DRUM_BIT_SNARE;
            break;

        case MNA_STYLE_TECHNO_909:
            /* Driving 909 Club Techno: relentless 4x4, crisp 909 offbeat OH + 16th ride shimmer */
            if ((p & 3u) == 0u) { mask |= MNA_DRUM_BIT_KICK; acc |= MNA_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MNA_DRUM_BIT_CLAP | MNA_DRUM_BIT_SNARE); acc |= MNA_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MNA_DRUM_BIT_OH; acc |= MNA_DRUM_BIT_OH; }
            else mask |= MNA_DRUM_BIT_CH;
            if ((p & 1u) == 0u) mask |= MNA_DRUM_BIT_RIDE;
            break;

        case MNA_STYLE_DETROIT:
            /* Detroit Techno: 4x4 kick + syncopated snare/clap + driving ride */
            if ((p & 3u) == 0u) { mask |= MNA_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) mask |= MNA_DRUM_BIT_CLAP;
            if ((p == 7u || p == 14u) && mna_rng_unif(rng) < 0.45f + 0.35f * c) { mask |= MNA_DRUM_BIT_SNARE; vel = 72u; }
            if ((p & 3u) == 2u) mask |= MNA_DRUM_BIT_OH;
            if ((p & 1u) == 0u) mask |= MNA_DRUM_BIT_CH;
            if ((p & 3u) == 2u && (bar & 1u)) mask |= MNA_DRUM_BIT_RIDE;
            break;

        case MNA_STYLE_RAVE_92:
            /* 92 Warehouse Rave: hard 4x4 + breakbeat snare pickups + busy hats */
            if ((p & 3u) == 0u || (p == 14u && mna_rng_unif(rng) < 0.45f + 0.35f * c)) { mask |= MNA_DRUM_BIT_KICK; acc |= MNA_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u || (p == 10u && (bar & 1u))) { mask |= MNA_DRUM_BIT_SNARE; acc |= MNA_DRUM_BIT_SNARE; }
            if (p == 4u || p == 12u) mask |= MNA_DRUM_BIT_CLAP;
            if ((p & 3u) == 2u) mask |= MNA_DRUM_BIT_OH;
            else mask |= MNA_DRUM_BIT_CH;
            break;

        case MNA_STYLE_ELECTRO_808:
            /* Syncopated 808 Electro: broken kick (1, 7, 11), crisp snare 5/13, 808 cowbell! */
            if (p == 0u || p == 6u || p == 10u) { mask |= MNA_DRUM_BIT_KICK; acc |= MNA_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MNA_DRUM_BIT_SNARE | MNA_DRUM_BIT_CLAP); acc |= MNA_DRUM_BIT_SNARE; }
            mask |= MNA_DRUM_BIT_CH;
            if (p == 14u) { mask &= (uint8_t)~MNA_DRUM_BIT_CH; mask |= MNA_DRUM_BIT_OH; }
            if (p == 2u || p == 7u || p == 11u || p == 15u) {
                if (mna_rng_unif(rng) < 0.55f + 0.30f * c) mask |= MNA_DRUM_BIT_RIDE; /* 808 cowbell */
            }
            break;

        default: /* MNA_STYLE_HYPNO_MIN */
            if ((p & 3u) == 0u) { mask |= MNA_DRUM_BIT_KICK; acc |= MNA_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { if (mna_rng_unif(rng) < 0.70f) mask |= MNA_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) mask |= MNA_DRUM_BIT_CH;
            if (euclid_hit(p, euclid_k, 16u, euclid_rot)) mask |= MNA_DRUM_BIT_CH;
            if (p == 10u && (bar == 1u || bar == 3u)) mask |= MNA_DRUM_BIT_OH;
            break;
        }

        if (c > 0.15f) {
            if ((p == 14u || p == 15u) && bar == 3u && mna_rng_unif(rng) < c * 0.65f) {
                mask |= MNA_DRUM_BIT_SNARE;
            }
            if (c > 0.55f && euclid_hit(p, euclid_k, 16u, euclid_rot) && mna_rng_unif(rng) < (c - 0.45f) * 0.30f) {
                mask |= MNA_DRUM_BIT_RIDE;
            }
            int dv = (int)(mna_rng_gauss_approx(rng) * (5.0f + 14.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 48 ? 48 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = 0;
    }
}

/* Build 3-5 anchor notes in the detected Acid scale for hypnotic, unforgettable 303-style riffs */
static void pick_acid_anchors(uint8_t root_pc, uint8_t scale, uint8_t base_oct, uint8_t out_anchors[5], uint8_t *out_cnt, uint32_t *rng)
{
    uint8_t slen = k_scale_lens[scale % MNA_SCALE_COUNT];
    uint8_t cnt = (uint8_t)(3u + (mna_rng_next(rng) % 3u)); /* 3, 4, or 5 anchor notes */
    uint8_t base = (uint8_t)(base_oct + (root_pc % 12u));
    out_anchors[0] = base; /* Always root */
    /* Classic acid intervals: minor 3rd/b2, 5th, b7, octave */
    out_anchors[1] = (uint8_t)(base + k_scale_deg[scale % MNA_SCALE_COUNT][(1u + (mna_rng_next(rng) % 2u)) % slen]);
    out_anchors[2] = (uint8_t)(base + k_scale_deg[scale % MNA_SCALE_COUNT][(slen > 4u ? 4u : 3u) % slen]);
    out_anchors[3] = (uint8_t)(base + k_scale_deg[scale % MNA_SCALE_COUNT][(slen - 1u) % slen]);
    out_anchors[4] = (uint8_t)(base + 12u);
    *out_cnt = cnt;
}

static void build_acid_a_pattern(mna_scene_t *sc, const mna_harmony_ctx_t *h, mna_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->acid_a, 0, sizeof(sc->acid_a));
    float c = (float)chaos * 0.01f;

    uint8_t anchors[5];
    uint8_t n_anc = 4u;
    pick_acid_anchors(h->root_pc, h->scale, 36u, anchors, &n_anc, rng); /* C2..B2 primary acid register */

    /* 4 distinct 303 Acid motif archetypes:
     * 0=Classic Syncopated Squelch, 1=Pedal-Tone Octave Bounce, 2=Ascending Acid Climb, 3=Hypnotic 3-over-4 Polyrhythm */
    uint8_t arch = (uint8_t)(mna_rng_next(rng) % 4u);
    mna_mel_step_t motif[16];
    memset(motif, 0, sizeof(motif));

    float dens = (style == MNA_STYLE_HYPNO_MIN) ? 0.56f : ((style == MNA_STYLE_RAVE_92) ? 0.80f : 0.72f);
    dens = mna_clampf(dens + (c - 0.35f) * 0.25f, 0.45f, 0.92f);

    for (uint8_t p = 0u; p < 16u; ++p) {
        bool place = false;
        if (arch == 1u)      place = (p == 0u || p == 2u || p == 3u || p == 6u || p == 8u || p == 10u || p == 14u || (mna_rng_unif(rng) < dens * 0.45f));
        else if (arch == 2u) place = (p == 0u || (p % 2u == 0u && mna_rng_unif(rng) < dens + 0.15f) || mna_rng_unif(rng) < dens * 0.65f);
        else if (arch == 3u) place = ((p % 3u) == 0u) || (p == 14u) || (mna_rng_unif(rng) < dens * 0.35f);
        else                 place = (p == 0u || p == 3u || p == 6u || p == 10u) ? (mna_rng_unif(rng) < dens + 0.16f) : (mna_rng_unif(rng) < dens);
        if (p == 0u) place = true;
        if (!place) continue;

        uint8_t note = anchors[0];
        if (arch == 1u) {
            /* Pedal root on strong beats, octave/5th bounce on offbeats */
            note = ((p & 3u) == 0u) ? anchors[0] : ((p & 1u) ? (uint8_t)(anchors[0] + 12u) : anchors[1u + (mna_rng_next(rng) % (n_anc - 1u))]);
        } else if (arch == 2u) {
            /* Ascending acid staircase across the bar */
            note = anchors[(p / 3u) % n_anc];
            if (p >= 10u && mna_rng_unif(rng) < 0.55f) note = (uint8_t)(note + 12u);
        } else if (arch == 3u) {
            /* 3-step hypnotic cycling motif */
            note = anchors[(p / 3u) % 3u];
            if ((p % 3u) == 0u && p > 0u && mna_rng_unif(rng) < 0.45f) note = (uint8_t)(note + 12u);
        } else {
            note = (p == 0u || (p & 3u) == 0u) ? anchors[0] : anchors[mna_rng_next(rng) % n_anc];
            if (p != 0u && ((p & 3u) == 2u || (p & 3u) == 3u) && mna_rng_unif(rng) < 0.24f + 0.22f * c) {
                note = (uint8_t)(note + 12u);
            }
        }
        bool is_offbeat = ((p & 3u) != 0u);
        bool accent = (is_offbeat && mna_rng_unif(rng) < 0.36f + 0.34f * c) || (p == 0u && mna_rng_unif(rng) < 0.35f);
        bool slide = (mna_rng_unif(rng) < 0.24f + 0.28f * c);

        motif[p].note     = note;
        motif[p].vel      = accent ? 122u : 94u;
        motif[p].flags    = (uint8_t)(MNA_STEP_GATE | (slide ? MNA_STEP_SLIDE : 0u) | (accent ? MNA_STEP_ACCENT : 0u));
        motif[p].gate_len = slide ? 2u : 1u;
    }

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            sc->acid_a[s] = motif[p];
            /* Subtle bar 2 & bar 4 turnaround variation (keeps hypnotic acid groove alive!) */
            if (bar > 0u && p >= 12u && mna_rng_unif(rng) < 0.20f + 0.45f * c) {
                if (sc->acid_a[s].flags & MNA_STEP_GATE) {
                    uint8_t nn = anchors[mna_rng_next(rng) % n_anc];
                    if (bar == 3u && mna_rng_unif(rng) < 0.5f) nn = (uint8_t)(nn + 12u);
                    sc->acid_a[s].note = nn;
                    if (mna_rng_unif(rng) < 0.45f) sc->acid_a[s].flags |= MNA_STEP_ACCENT;
                }
            }
        }
    }
}

static void build_acid_b_pattern(mna_scene_t *sc, const mna_harmony_ctx_t *h, mna_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->acid_b, 0, sizeof(sc->acid_b));
    float c = (float)chaos * 0.01f;

    uint8_t anchors[5];
    uint8_t n_anc = 4u;
    pick_acid_anchors(h->root_pc, h->scale, 48u, anchors, &n_anc, rng); /* One octave above ACID A */

    /* Call-and-response: ACID B fills the rests & answers ACID A's accents! */
    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool a_active = (sc->acid_a[s].flags & MNA_STEP_GATE) != 0u;
            bool a_accent = (sc->acid_a[s].flags & MNA_STEP_ACCENT) != 0u;

            /* Higher chance to answer when ACID A rests or in second half of bar (steps 8..15) */
            float prob = !a_active ? (0.58f + 0.25f * c)
                       : (a_accent ? (0.14f + 0.22f * c) : (0.28f + 0.30f * c));
            if (p >= 8u) prob += 0.14f;
            if (style == MNA_STYLE_HYPNO_MIN) prob *= 0.78f;

            if (mna_rng_unif(rng) > prob) continue;

            uint8_t note = anchors[mna_rng_next(rng) % n_anc];
            if (mna_rng_unif(rng) < 0.22f + 0.22f * c) note = (uint8_t)(note + 12u);
            note = mna_quantize_to_scale(note, h->root_pc, h->scale);
            while (note > 74u) note = (uint8_t)(note - 12u);

            bool accent = ((p & 3u) == 2u || (p & 3u) == 3u) && (mna_rng_unif(rng) < 0.32f + 0.32f * c);
            bool slide  = (mna_rng_unif(rng) < 0.24f + 0.28f * c);

            sc->acid_b[s].note     = note;
            sc->acid_b[s].vel      = accent ? 116u : 88u;
            sc->acid_b[s].flags    = (uint8_t)(MNA_STEP_GATE | (slide ? MNA_STEP_SLIDE : 0u) | (accent ? MNA_STEP_ACCENT : 0u));
            sc->acid_b[s].gate_len = slide ? 2u : 1u;
        }
    }
}

static void build_rave_hi_pattern(mna_scene_t *sc, const mna_harmony_ctx_t *h, mna_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->rave_hi, 0, sizeof(sc->rave_hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MNA_SCALE_COUNT];
    uint8_t arch = (uint8_t)(mna_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t root_hi = (uint8_t)(60u + broot);

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            uint8_t glen = 3u;
            uint8_t note = root_hi;

            if (style == MNA_STYLE_RAVE_92 || style == MNA_STYLE_ACID_HOUSE) {
                if (arch == 0u)      hit = (p == 0u || p == 6u || (p == 12u && mna_rng_unif(rng) < 0.60f + 0.25f * c));
                else if (arch == 1u) hit = (p == 0u || p == 3u || p == 6u || p == 10u);
                else if (arch == 2u) hit = (p == 2u || p == 8u || p == 14u);
                else                 hit = (p == 0u || p == 4u || p == 11u || p == 14u);
                if (hit) {
                    glen = (p == 0u) ? 4u : 2u;
                    if (p == 6u || p == 10u) note = mna_quantize_to_scale((uint8_t)(root_hi + 7u), h->root_pc, h->scale);
                    else if (p == 14u) note = (uint8_t)(root_hi + 12u);
                }
            } else if (style == MNA_STYLE_DETROIT) {
                if (arch == 0u)      hit = ((p == 0u && (bar == 0u || bar == 2u)) || (p == 10u && mna_rng_unif(rng) < 0.45f + 0.35f * c));
                else if (arch == 1u) hit = (p == 0u || (p == 6u && (bar & 1u)));
                else if (arch == 2u) hit = (p == 2u || p == 10u) && ((bar & 1u) == 0u || c > 0.35f);
                else                 hit = (p == 0u && bar == 0u) || (p == 8u && bar == 1u) || (p == 4u && bar == 2u) || (p == 12u && bar == 3u);
                if (hit) {
                    glen = (arch == 2u) ? 3u : 7u;
                    if (bar == 2u || p == 10u) note = mna_quantize_to_scale((uint8_t)(root_hi + 5u), h->root_pc, h->scale);
                    else if (bar == 3u) note = mna_quantize_to_scale((uint8_t)(root_hi + 7u), h->root_pc, h->scale);
                }
            } else if (style == MNA_STYLE_ELECTRO_808) {
                bool slot = (arch == 0u) ? (p == 2u || p == 6u || p == 10u || p == 14u)
                          : ((arch == 1u) ? (p == 0u || p == 3u || p == 6u || p == 9u || p == 12u)
                          : ((arch == 2u) ? (p == 1u || p == 4u || p == 7u || p == 11u || p == 14u)
                                          : (p == 0u || p == 4u || p == 8u || p == 12u)));
                if (slot && mna_rng_unif(rng) < 0.55f + 0.35f * c) {
                    hit = true;
                    glen = 2u;
                    uint8_t deg = (uint8_t)((p + bar + arch) % slen);
                    note = (uint8_t)(72u + ((h->root_pc + k_scale_deg[h->scale % MNA_SCALE_COUNT][deg]) % 12u));
                }
            } else { /* TECHNO 909 / HYPNO MIN */
                if (arch == 0u)      hit = ((p == 0u && (bar & 1u) == 0u) || (p == 10u && mna_rng_unif(rng) < 0.45f + 0.40f * c));
                else if (arch == 1u) hit = (p == 3u || p == 9u || p == 15u) && (mna_rng_unif(rng) < 0.60f + 0.30f * c);
                else if (arch == 2u) hit = (p == 6u || p == 14u);
                else                 hit = (p == 0u || p == 12u) && ((bar & 1u) == 1u);
                if (hit) {
                    glen = (arch == 1u) ? 2u : 4u;
                    if (p == 10u || p == 14u || p == 15u) note = (uint8_t)(root_hi + 12u);
                    else if (p == 6u || p == 9u) note = mna_quantize_to_scale((uint8_t)(root_hi + 7u), h->root_pc, h->scale);
                }
            }

            if (hit) {
                sc->rave_hi[s].note     = note;
                sc->rave_hi[s].vel      = (uint8_t)(78u + (p == 0u ? 18u : 0u));
                sc->rave_hi[s].flags    = MNA_STEP_GATE;
                sc->rave_hi[s].gate_len = glen;
            }
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mna_gen_full_track(mna_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) {
        proj->style = (uint8_t)(mna_rng_next(rng) % MNA_STYLE_COUNT);
    }
    mna_style_t st = (mna_style_t)(proj->style % MNA_STYLE_COUNT);

    static const uint8_t k_acid_roots[8] = { 0u, 2u, 3u, 5u, 7u, 8u, 9u, 10u }; /* C, D, Eb, F, G, Ab, A, Bb */
    proj->root_pc = k_acid_roots[mna_rng_next(rng) % 8u];

    switch (st) {
    case MNA_STYLE_ACID_HOUSE:  proj->scale = (c > 0.55f) ? MNA_SCALE_DORIAN : MNA_SCALE_MINOR; proj->bpm = 126u; proj->swing = 54u; break;
    case MNA_STYLE_TECHNO_909:  proj->scale = (c > 0.45f) ? MNA_SCALE_PHRYGIAN : MNA_SCALE_MINOR; proj->bpm = 134u; proj->swing = 50u; break;
    case MNA_STYLE_DETROIT:     proj->scale = MNA_SCALE_DORIAN; proj->bpm = 128u; proj->swing = 52u; break;
    case MNA_STYLE_RAVE_92:     proj->scale = (c > 0.60f) ? MNA_SCALE_PENTA : MNA_SCALE_MINOR; proj->bpm = 140u; proj->swing = 51u; break;
    case MNA_STYLE_ELECTRO_808: proj->scale = (c > 0.55f) ? MNA_SCALE_HIJAZ : MNA_SCALE_MINOR; proj->bpm = 124u; proj->swing = 53u; break;
    default:                    proj->scale = MNA_SCALE_PHRYGIAN; proj->bpm = 130u; proj->swing = 50u; break;
    }

    /* Curated 4-track Acid presets per club style */
    static const uint8_t k_style_presets[MNA_STYLE_COUNT][4] = {
        { MNA_KIT_ACID_HOUSE,  MNA_ACIDA_CLASSIC_SAW, MNA_ACIDB_LIQUID_SQR,  MNA_RAVE_STAB        },
        { MNA_KIT_909_TECHNO,  MNA_ACIDA_DEVIL_OVRDR, MNA_ACIDB_SCREAM_DIST, MNA_RAVE_WAREHOUSE   },
        { MNA_KIT_909_TECHNO,  MNA_ACIDA_HOLLOW_SQR,  MNA_ACIDB_UPPER_SAW,   MNA_RAVE_DETROIT_PAD },
        { MNA_KIT_RAVE_BREAK,  MNA_ACIDA_RAVE_RESO,   MNA_ACIDB_ACID_STAB,   MNA_RAVE_STAB        },
        { MNA_KIT_808_ELECTRO, MNA_ACIDA_SUB_ACID,    MNA_ACIDB_SYNC_LEAD,   MNA_RAVE_LASER_BELL  },
        { MNA_KIT_MINIMAL_909, MNA_ACIDA_SQUELCH_24D, MNA_ACIDB_HYPNO_18DB,  MNA_RAVE_CYBER_ARP   }
    };

    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        uint8_t p_id = k_style_presets[st][t];
        if (c > 0.65f && mna_rng_unif(rng) < (c - 0.5f)) {
            p_id = (uint8_t)(mna_rng_next(rng) % MNA_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mna_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    /* Polymetric Acid magic in HYPNO MIN or high CAOS (e.g. ACID B = 12 steps vs Drums 16!) */
    proj->tracks[MNA_TRK_DRUMS].length   = 16u;
    proj->tracks[MNA_TRK_ACID_A].length  = 16u;
    proj->tracks[MNA_TRK_ACID_B].length  = (st == MNA_STYLE_HYPNO_MIN || (c > 0.72f && (mna_rng_next(rng) & 1u))) ? 12u : 16u;
    proj->tracks[MNA_TRK_RAVE_HI].length = (st == MNA_STYLE_DETROIT) ? 32u : 16u;

    mna_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = h.root_pc;
        h.bar_qual[b]  = (proj->scale == MNA_SCALE_MAJOR) ? 1u : 0u;
    }

    mna_scene_t *sc = &proj->scenes[proj->active_scene % MNA_NUM_SCENES];
    build_drums_pattern(sc, st, proj->chaos, rng);
    build_acid_a_pattern(sc, &h, st, proj->chaos, rng);
    build_acid_b_pattern(sc, &h, st, proj->chaos, rng);
    build_rave_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mna_gen_vary_track_pattern(mna_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MNA_NUM_TRACKS;

    /* ALWAYS run live harmony analyzer before any pattern variation! */
    mna_harmony_ctx_t h;
    mna_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale   = h.scale;

    mna_scene_t *sc = &proj->scenes[proj->active_scene % MNA_NUM_SCENES];
    mna_scene_t cand;
    memcpy(&cand, sc, sizeof(cand));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.62f + 0.34f * c;
    mna_style_t st = (mna_style_t)(proj->style % MNA_STYLE_COUNT);

    if (track_id == MNA_TRK_DRUMS) {
        mna_style_t dst = (mna_style_t)((st + 1u + (mna_rng_next(rng) % (MNA_STYLE_COUNT - 1u))) % MNA_STYLE_COUNT);
        build_drums_pattern(&cand, dst, proj->chaos, rng);
        float drum_mut = 0.58f + 0.35f * c;
        for (uint8_t s = 0u; s < MNA_MAX_STEPS; ++s) {
            bool anchor = ((s & 15u) == 0u);
            if (mna_rng_unif(rng) < (anchor ? drum_mut * 0.25f : drum_mut)) {
                sc->drums[s] = cand.drums[s];
            }
        }
        if (proj->chaos < 85u) sc->drums[0].mask |= MNA_DRUM_BIT_KICK;
    } else if (track_id == MNA_TRK_ACID_A) {
        build_acid_a_pattern(&cand, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MNA_MAX_STEPS; ++s) {
            if (mna_rng_unif(rng) < mut_prob) {
                sc->acid_a[s] = cand.acid_a[s];
            } else if ((sc->acid_a[s].flags & MNA_STEP_GATE) && mna_rng_unif(rng) < 0.30f + 0.35f * c) {
                /* Acid octave flip / accent / slide mutation locked to detected scale */
                if (mna_rng_next(rng) & 1u) sc->acid_a[s].flags ^= MNA_STEP_ACCENT;
                else sc->acid_a[s].flags ^= MNA_STEP_SLIDE;
                sc->acid_a[s].note = mna_quantize_to_scale(sc->acid_a[s].note, h.root_pc, h.scale);
            }
        }
    } else if (track_id == MNA_TRK_ACID_B) {
        build_acid_b_pattern(&cand, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MNA_MAX_STEPS; ++s) {
            if (mna_rng_unif(rng) < mut_prob) {
                sc->acid_b[s] = cand.acid_b[s];
            } else if ((sc->acid_b[s].flags & MNA_STEP_GATE) && mna_rng_unif(rng) < 0.35f + 0.35f * c) {
                sc->acid_b[s].note = mna_quantize_to_scale(sc->acid_b[s].note, h.root_pc, h.scale);
                sc->acid_b[s].flags ^= MNA_STEP_SLIDE;
            }
        }
    } else {
        build_rave_hi_pattern(&cand, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MNA_MAX_STEPS; ++s) {
            if (mna_rng_unif(rng) < mut_prob) {
                sc->rave_hi[s] = cand.rave_hi[s];
            }
        }
    }
    /* Timbre preset and p[0..3] strictly UNTOUCHED! */
}

void mna_gen_mutate_track_params(mna_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MNA_NUM_TRACKS;
    mna_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.42f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mna_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mna_rng_next(rng) & 1u) ? 5 : -5;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MNA_TRK_DRUMS) ? 24 : 14;
        int hi = (i == 0u && track_id == MNA_TRK_DRUMS) ? 78 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mna_gen_new_track_preset(mna_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MNA_NUM_TRACKS;
    mna_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur  = tc->preset % MNA_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mna_rng_next(rng) % (MNA_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MNA_NUM_PRESETS);
    tc->preset = next;
    mna_preset_defaults(track_id, next, tc->p);
    mna_gen_mutate_track_params(proj, track_id, rng);
}

void mna_gen_clear_track(mna_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mna_scene_t *sc = &proj->scenes[proj->active_scene % MNA_NUM_SCENES];
    switch (track_id % MNA_NUM_TRACKS) {
    case MNA_TRK_DRUMS:   memset(sc->drums,   0, sizeof(sc->drums));   break;
    case MNA_TRK_ACID_A:  memset(sc->acid_a,  0, sizeof(sc->acid_a));  break;
    case MNA_TRK_ACID_B:  memset(sc->acid_b,  0, sizeof(sc->acid_b));  break;
    default:              memset(sc->rave_hi, 0, sizeof(sc->rave_hi)); break;
    }
}

/* ==================== AUTHENTIC 16-BAR ACID DJ AUTO-MIX (6 GLO TAP) ==================== */

const char *mna_automix_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "HYP", "RIS", "BRK", "SLM", "A/B", "DUB", "VAR" };
    return k_ph[phase % 7u];
}

void mna_automix_init(mna_automix_t *am)
{
    if (!am) return;
    memset(am, 0, sizeof(*am));
}

void mna_automix_set_active(mna_automix_t *am, mna_project_t *proj, bool on)
{
    if (!am || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        /* Snapshot user's existing Acid beat, mutes, filter cutoffs & FX cleanly! */
        am->bar_count = 0u;
        am->phase     = 0u; /* HYP */
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            am->saved_mutes[t] = proj->tracks[t].mute;
            am->saved_volumes[t] = proj->tracks[t].volume;
            am->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 80u;
        }
        am->saved_acid_a_cut = proj->tracks[MNA_TRK_ACID_A].p[0];
        am->saved_acid_a_res = proj->tracks[MNA_TRK_ACID_A].p[1];
        am->saved_acid_b_cut = proj->tracks[MNA_TRK_ACID_B].p[0];
        am->saved_acid_b_res = proj->tracks[MNA_TRK_ACID_B].p[1];
        am->saved_flt_mix    = proj->fx.flt_mix;
        am->saved_flt_cut    = proj->fx.flt_cutoff;
        am->saved_dly_mix    = proj->fx.dly_mix;
        am->saved_dly_fb     = proj->fx.dly_fb;
        am->has_snapshot     = true;
    } else if (am->has_snapshot) {
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = am->saved_mutes[t];
            proj->tracks[t].volume = am->saved_volumes[t];
        }
        proj->tracks[MNA_TRK_ACID_A].p[0] = am->saved_acid_a_cut;
        proj->tracks[MNA_TRK_ACID_A].p[1] = am->saved_acid_a_res;
        proj->tracks[MNA_TRK_ACID_B].p[0] = am->saved_acid_b_cut;
        proj->tracks[MNA_TRK_ACID_B].p[1] = am->saved_acid_b_res;
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        proj->fx.dly_mix    = am->saved_dly_mix;
        proj->fx.dly_fb     = am->saved_dly_fb;
        am->has_snapshot    = false;
    }
}

static uint8_t clamp_u8_int(int v, int lo, int hi)
{
    if (v < lo) return (uint8_t)lo;
    if (v > hi) return (uint8_t)hi;
    return (uint8_t)v;
}

void mna_automix_on_bar(mna_automix_t *am, mna_project_t *proj, uint32_t *rng)
{
    if (!am || !proj || !rng || !proj->auto_mode) return;
    am->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = am->bar_count & 15u; /* 16-bar Acid Club Set Cycle */

    if (cycle == 0u) {
        /* Bar 1: EXPLOSIVE KICK + ACID SLAM! All tracks in, filter wide & punchy! */
        am->phase = 3u; /* SLM */
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            proj->tracks[t].volume = am->target_volumes[t];
        }
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        proj->fx.dly_mix    = am->saved_dly_mix;
        proj->fx.dly_fb     = am->saved_dly_fb;
        proj->tracks[MNA_TRK_ACID_A].p[0] = am->saved_acid_a_cut;
        proj->tracks[MNA_TRK_ACID_A].p[1] = am->saved_acid_a_res;
        proj->tracks[MNA_TRK_ACID_B].p[0] = am->saved_acid_b_cut;
        proj->tracks[MNA_TRK_ACID_B].p[1] = am->saved_acid_b_res;
    } else if (cycle >= 1u && cycle <= 3u) {
        /* Bars 2..4: Progressive 4-bar Acid Cutoff + Resonance Opening Build! */
        am->phase = (cycle == 1u) ? 0u : 1u; /* HYP -> RIS */
        int step_up = (int)cycle * (int)(6.0f + 8.0f * c);
        proj->tracks[MNA_TRK_ACID_A].p[0] = clamp_u8_int((int)am->saved_acid_a_cut + step_up, 18, 92);
        proj->tracks[MNA_TRK_ACID_A].p[1] = clamp_u8_int((int)am->saved_acid_a_res + step_up / 2, 35, 95);
        proj->tracks[MNA_TRK_ACID_B].p[0] = clamp_u8_int((int)am->saved_acid_b_cut + step_up, 22, 94);
        proj->tracks[MNA_TRK_ACID_B].p[1] = clamp_u8_int((int)am->saved_acid_b_res + step_up / 2, 35, 95);
    } else if (cycle == 4u || cycle == 5u) {
        /* Bars 5..6: ACID A <-> ACID B Call-and-Response Drops */
        am->phase = 4u; /* A/B */
        if (cycle == 4u) {
            proj->tracks[MNA_TRK_ACID_B].mute = 1u;
            proj->tracks[MNA_TRK_RAVE_HI].mute = 0u;
        } else {
            proj->tracks[MNA_TRK_ACID_B].mute = 0u;
            if (c > 0.25f) proj->tracks[MNA_TRK_ACID_A].mute = 1u;
        }
    } else if (cycle == 6u || cycle == 7u) {
        /* Bars 7..8: 2-Bar Kick-Out Tension Breakdown + Rising HPF + Dub Echo! */
        am->phase = 2u; /* BRK */
        proj->tracks[MNA_TRK_DRUMS].mute  = 1u;
        proj->tracks[MNA_TRK_ACID_A].mute = 0u;
        proj->tracks[MNA_TRK_ACID_B].mute = 0u;
        proj->tracks[MNA_TRK_RAVE_HI].mute = 0u;
        uint8_t hpf_cut = (cycle == 6u) ? 62u : 72u;
        proj->fx.flt_mix    = (uint8_t)(48u + (uint8_t)(c * 38.0f));
        proj->fx.flt_cutoff = hpf_cut;
        proj->fx.dly_mix    = (uint8_t)(28u + (uint8_t)(c * 34.0f));
        proj->fx.dly_fb     = (uint8_t)(52u + (uint8_t)(c * 24.0f));
        proj->tracks[MNA_TRK_ACID_A].p[0] = clamp_u8_int((int)am->saved_acid_a_cut + 24, 24, 92);
        proj->tracks[MNA_TRK_ACID_A].p[1] = clamp_u8_int((int)am->saved_acid_a_res + 16, 45, 96);
    } else if (cycle == 8u) {
        /* Bar 9: EXPLOSIVE KICK + ACID SLAM back into main club drop! */
        am->phase = 3u; /* SLM */
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            proj->tracks[t].volume = am->target_volumes[t];
        }
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        proj->fx.dly_mix    = am->saved_dly_mix;
        proj->fx.dly_fb     = am->saved_dly_fb;
        /* Evolve 1 Acid/Drum track harmonically on the drop scaled by CAOS */
        if (mna_rng_unif(rng) < 0.45f + 0.50f * c) {
            uint8_t t = (uint8_t)(mna_rng_next(rng) % MNA_NUM_TRACKS);
            mna_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 10u || cycle == 11u) {
        /* Bars 11..12: Acid Dub Throw */
        am->phase = 5u; /* DUB */
        if (c > 0.15f) {
            proj->fx.dly_mix = (uint8_t)(26u + (uint8_t)(c * 36.0f));
            proj->fx.dly_fb  = (uint8_t)(46u + (uint8_t)(c * 28.0f));
        }
    } else if (cycle == 12u || cycle == 13u) {
        /* Bars 13..14: CAOS-scaled Accent/Slide & Timbre Mutations */
        am->phase = 6u; /* VAR */
        proj->fx.dly_mix = am->saved_dly_mix;
        proj->fx.dly_fb  = am->saved_dly_fb;
        if (c > 0.20f && mna_rng_unif(rng) < 0.45f + 0.50f * c) {
            mna_scene_t *sc = &proj->scenes[proj->active_scene % MNA_NUM_SCENES];
            for (uint8_t s = 0u; s < 16u; ++s) {
                if ((sc->acid_a[s].flags & MNA_STEP_GATE) && mna_rng_unif(rng) < 0.18f * c) {
                    sc->acid_a[s].flags ^= ((mna_rng_next(rng) & 1u) ? MNA_STEP_ACCENT : MNA_STEP_SLIDE);
                }
            }
            uint8_t t = (uint8_t)(1u + (mna_rng_next(rng) % 3u));
            mna_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 14u || cycle == 15u) {
        /* Bars 15..16: Turnaround Tension Build + HPF Sweep into Bar 1 Slam! */
        am->phase = 1u; /* RIS */
        proj->fx.flt_mix    = (uint8_t)(38u + (uint8_t)(c * 42.0f));
        proj->fx.flt_cutoff = (cycle == 14u) ? 60u : 70u;
        if (cycle == 15u && c > 0.40f) proj->tracks[MNA_TRK_DRUMS].mute = 1u;
    } else {
        am->phase = 0u; /* HYP */
    }

    /* Smoothly swell any manually lowered active channel back up to target mix volume */
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < am->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > am->target_volumes[t]) ? am->target_volumes[t] : next_v;
        }
    }
}
