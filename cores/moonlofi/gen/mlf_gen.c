/* MOONLOFI Lo-Fi Jazz Harmony Analyzer, CAOS Generator & Cozy Tape Auto-Mix (6 GLO)
 * Styles: RAINY LOFI (78), JAZZ HOP (86), COZY TAPE (74), STUDY CHILL (82), DUSTY BOOM (88), MIDNIGHT DUB (80)
 * Harmony: Maj7/Min9/ii-V-I smooth L1 voice-leading (Bill Evans Rootless A/B), anti-b9 guard, laid-back swing.
 * Auto-Mix: 16-bar Cozy Tape cycle (PKT -> UDW -> RNY -> RET -> JAZ -> VAR) starting from existing beat! */
#include "mlf/gen.h"
#include "mlf/dsp.h"
#include "mlf/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MLF_SCALE_COUNT] = {
    "MAJ", "DOR", "MIN", "LYD", "MIX", "PNT", "QRT"
};

static const char *k_style_names[MLF_STYLE_COUNT] = {
    "RAINY LOFI", "JAZZ HOP", "COZY TAPE", "STUDY CHILL", "DUSTY BOOM", "MIDNIGHT DUB"
};

/* Exact verified pitch-class bitmasks (bit 0 = root .. bit 11 = maj7) */
static const uint16_t k_lofi_masks[MLF_SCALE_COUNT] = {
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11), /* MAJOR */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10), /* DORIAN */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10), /* AEOLIAN */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<6)|(1u<<7)|(1u<<9)|(1u<<11), /* LYDIAN */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10), /* MIXOLYDIAN */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<9),                  /* PENT_MAJ */
    (1u<<0)|(1u<<2)|(1u<<5)|(1u<<7)|(1u<<10)                  /* YO_QUARTAL */
};

static const uint8_t k_scale_lens[MLF_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MLF_SCALE_COUNT][7] = {
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 6, 7, 9, 11 },
    { 0, 2, 4, 5, 7, 9, 10 },
    { 0, 2, 4, 7, 9, 0,  0 },
    { 0, 2, 5, 7, 10,0,  0 }
};

/* Curated Cozy Lo-Fi Jazz progressions (relative semitones + quality: 0=min9, 1=maj9, 2=dom9, 3=sus2) */
typedef struct {
    int8_t  roots[4];
    uint8_t qual[4];
} mlf_prog_t;

static const mlf_prog_t k_progs[MLF_STYLE_COUNT][6] = {
    /* RAINY LOFI */
    { { { 2, 7, 0, 9 },  { 0, 2, 1, 0 } }, { { 5, 4, 2, 0 },  { 1, 0, 0, 1 } },
      { { 0, 4, 5, 7 },  { 1, 0, 1, 2 } }, { { 9, 2, 7, 0 },  { 0, 0, 2, 1 } },
      { { 5, 7, 4, 9 },  { 1, 2, 0, 0 } }, { { 2, 5, 0, 9 },  { 0, 1, 1, 0 } } },
    /* JAZZ HOP */
    { { { 2, 7, 0, 9 },  { 0, 2, 1, 0 } }, { { 4, 9, 2, 7 },  { 0, 0, 0, 2 } },
      { { 0, 5, 2, 7 },  { 0, 2, 0, 2 } }, { { 9, 5, 2, 7 },  { 0, 1, 0, 2 } },
      { { 0, 3, 5, 7 },  { 0, 1, 0, 2 } }, { { 2, 1, 0, 9 },  { 0, 2, 1, 0 } } },
    /* COZY TAPE */
    { { { 0, 9, 5, 7 },  { 1, 0, 1, 2 } }, { { 0, 5, 10, 0 }, { 0, 2, 1, 0 } },
      { { 0, 2, 4, 5 },  { 1, 0, 0, 1 } }, { { 5, 0, 2, 7 },  { 1, 1, 0, 2 } },
      { { 0, 7, 9, 5 },  { 1, 3, 0, 1 } }, { { 9, 5, 0, 7 },  { 0, 1, 1, 3 } } },
    /* STUDY CHILL */
    { { { 0, 5, 4, 9 },  { 1, 1, 0, 0 } }, { { 2, 5, 0, 7 },  { 0, 1, 1, 2 } },
      { { 0, 2, 5, 0 },  { 1, 3, 1, 1 } }, { { 4, 5, 2, 0 },  { 0, 1, 0, 1 } },
      { { 5, 2, 9, 0 },  { 1, 0, 0, 1 } }, { { 0, 9, 2, 5 },  { 1, 0, 0, 1 } } },
    /* DUSTY BOOM */
    { { { 0, 10, 8, 7 }, { 0, 2, 1, 2 } }, { { 0, 5, 10, 0 }, { 0, 0, 2, 0 } },
      { { 0, 3, 8, 7 },  { 0, 1, 1, 2 } }, { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },
      { { 0, 2, 5, 7 },  { 0, 3, 0, 2 } }, { { 0, 10, 5, 8 }, { 0, 1, 0, 1 } } },
    /* MIDNIGHT DUB */
    { { { 0, 8, 5, 0 },  { 0, 1, 0, 0 } }, { { 0, 2, 10, 0 }, { 0, 3, 1, 0 } },
      { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } }, { { 0, 5, 8, 7 },  { 0, 0, 1, 2 } },
      { { 0, 7, 8, 5 },  { 0, 3, 1, 0 } }, { { 0, 10, 5, 7 }, { 0, 1, 0, 2 } } }
};

const char *mlf_note_name_pc(uint8_t pc) { return k_note_pc[pc % 12u]; }
const char *mlf_scale_short(uint8_t scale) { return k_scale_short[scale % MLF_SCALE_COUNT]; }
const char *mlf_style_name(uint8_t style) { return k_style_names[style % MLF_STYLE_COUNT]; }

bool mlf_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_lofi_masks[scale % MLF_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mlf_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mlf_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mlf_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mlf_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

/* Anti-b9 guard: avoid harsh minor-9th / minor-2nd clash against active Jazz chord tones */
static uint8_t guard_anti_b9(uint8_t lead_note, uint8_t chord_root_pc, uint8_t chord_qual, uint8_t key_root, uint8_t scale)
{
    if (lead_note == 0u) return 0u;
    uint8_t chord_pcs[3];
    chord_pcs[0] = chord_root_pc % 12u;
    chord_pcs[1] = (uint8_t)((chord_root_pc + (chord_qual == 1u || chord_qual == 2u ? 4u : (chord_qual == 3u ? 2u : 3u))) % 12u);
    chord_pcs[2] = (uint8_t)((chord_root_pc + 7u) % 12u);

    uint8_t hpc = (uint8_t)(lead_note % 12u);
    for (int i = 0; i < 3; ++i) {
        uint8_t diff = (uint8_t)((hpc + 12u - chord_pcs[i]) % 12u);
        if (diff == 1u) {
            uint8_t alt = mlf_quantize_to_scale((uint8_t)(lead_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mlf_quantize_to_scale((uint8_t)(lead_note - 1u), key_root, scale);
        }
    }
    return lead_note;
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

/* ==================== LIVE HARMONY & TONALITY ANALYZER ==================== */

void mlf_analyze_harmony(const mlf_project_t *proj, mlf_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mlf_scene_t *sc = &proj->scenes[proj->active_scene % MLF_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MLF_TRK_BASS].length;
    uint8_t clen = proj->tracks[MLF_TRK_CHORD].length;
    uint8_t llen = proj->tracks[MLF_TRK_LEAD].length;
    if (blen == 0u) blen = 16u;
    if (clen == 0u) clen = 16u;
    if (llen == 0u) llen = 16u;

    for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mlf_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mlf_mel_step_t *cs = &sc->chord[s % clen];
        if ((cs->flags & 1u) && cs->note > 0u) {
            uint8_t pc = (uint8_t)(cs->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mlf_mel_step_t *ls = &sc->lead[s % llen];
        if ((ls->flags & 1u) && ls->note > 0u) {
            uint8_t pc = (uint8_t)(ls->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale = proj->scale % MLF_SCALE_COUNT;
        const mlf_prog_t *pr = &k_progs[proj->style % MLF_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b] = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MLF_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MLF_SCALE_COUNT; ++sc_id) {
            uint16_t mask = k_lofi_masks[sc_id];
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
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MLF_SCALE_COUNT)) {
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
    out_ctx->scale = best_scale;
    out_ctx->confidence = (uint8_t)mlf_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) {
                max_w = bar_hist[b][pc];
                broot = pc;
            }
        }
        if (max_w == 0u) {
            broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        }
        out_ctx->bar_roots[b] = broot;
        bool has_m3 = mlf_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mlf_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        bool has_b7 = mlf_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 10u) % 12u));
        if (has_M3 && has_b7) out_ctx->bar_qual[b] = 2u;
        else if (has_M3)      out_ctx->bar_qual[b] = 1u;
        else if (has_m3)      out_ctx->bar_qual[b] = 0u;
        else                  out_ctx->bar_qual[b] = 3u;
    }
}

/* ==================== PATTERN GENERATORS PER TRACK ==================== */

static void build_drums_pattern(mlf_scene_t *sc, uint8_t len, mlf_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t euclid_k = (uint8_t)(3u + (mlf_rng_next(rng) % 4u));
    uint8_t euclid_rot = (uint8_t)(mlf_rng_next(rng) % 8u);

    for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask = 0u;
        uint8_t acc = 0u;
        uint8_t vel = 88u;
        int8_t micro = 0;

        switch (style) {
        case MLF_STYLE_RAINY_LOFI:
            if (p == 0u || p == 7u || p == 10u) { mask |= MLF_DRUM_BIT_KICK; if (p == 0u) acc |= MLF_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MLF_DRUM_BIT_SNARE; acc |= MLF_DRUM_BIT_SNARE; micro = 4; }
            if ((p & 1u) == 0u && mlf_rng_unif(rng) < 0.85f) mask |= MLF_DRUM_BIT_CH;
            if (p == 14u && (bar == 1u || bar == 3u)) mask |= MLF_DRUM_BIT_OH;
            if (p == 15u && bar == 3u) mask |= MLF_DRUM_BIT_RIM;
            break;

        case MLF_STYLE_JAZZ_HOP:
            if (p == 0u || p == 8u || (p == 11u && mlf_rng_unif(rng) < 0.65f)) { mask |= MLF_DRUM_BIT_KICK; if (p == 0u) acc |= MLF_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MLF_DRUM_BIT_SNARE; micro = 3; }
            if (p == 0u || p == 4u || p == 6u || p == 8u || p == 12u || p == 14u) mask |= MLF_DRUM_BIT_CH;
            if (p == 14u) mask |= MLF_DRUM_BIT_OH;
            if ((p == 7u || p == 15u) && mlf_rng_unif(rng) < 0.35f + 0.35f * c) mask |= MLF_DRUM_BIT_RIM;
            break;

        case MLF_STYLE_COZY_TAPE:
            if (p == 0u || (p == 10u && mlf_rng_unif(rng) < 0.85f)) { mask |= MLF_DRUM_BIT_KICK; acc |= MLF_DRUM_BIT_KICK; }
            if (p == 6u && (bar & 1u)) mask |= MLF_DRUM_BIT_KICK;
            if (p == 4u || p == 12u) { mask |= MLF_DRUM_BIT_SNARE; micro = 5; }
            if (p == 2u || p == 6u || p == 10u || p == 14u) mask |= MLF_DRUM_BIT_CH;
            if (p == 9u && mlf_rng_unif(rng) < 0.25f + 0.35f * c) { mask |= MLF_DRUM_BIT_SNARE; vel = 44u; }
            break;

        case MLF_STYLE_STUDY_CHILL:
            if (p == 0u || p == 10u || (p == 7u && (bar == 1u || bar == 3u))) mask |= MLF_DRUM_BIT_KICK;
            if (p == 4u || p == 12u) { mask |= (MLF_DRUM_BIT_SNARE | MLF_DRUM_BIT_RIM); micro = 3; }
            if ((p & 1u) == 0u) mask |= MLF_DRUM_BIT_CH;
            if (p == 14u && bar == 3u) mask |= MLF_DRUM_BIT_OH;
            break;

        case MLF_STYLE_DUSTY_BOOM:
            if (p == 0u || p == 10u || (p == 7u && mlf_rng_unif(rng) < 0.70f)) { mask |= MLF_DRUM_BIT_KICK; if (p == 0u) acc |= MLF_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MLF_DRUM_BIT_SNARE | MLF_DRUM_BIT_CLAP); acc |= MLF_DRUM_BIT_SNARE; }
            if ((p == 9u || p == 15u) && mlf_rng_unif(rng) < 0.35f + 0.40f * c) { mask |= MLF_DRUM_BIT_SNARE; vel = 48u; }
            if ((p & 1u) == 0u) mask |= MLF_DRUM_BIT_CH;
            if (p == 14u && (bar & 1u)) mask |= MLF_DRUM_BIT_OH;
            break;

        default: /* MLF_STYLE_MIDNIGHT_DUB */
            if (p == 0u || p == 6u || p == 10u) { mask |= MLF_DRUM_BIT_KICK; if (p == 0u) acc |= MLF_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MLF_DRUM_BIT_RIM; acc |= MLF_DRUM_BIT_RIM; }
            if (p == 12u && (bar & 1u)) mask |= MLF_DRUM_BIT_CLAP;
            if ((p & 1u) == 0u) mask |= MLF_DRUM_BIT_CH;
            if (p == 14u) mask |= MLF_DRUM_BIT_OH;
            break;
        }

        if (c > 0.12f) {
            if ((p == 3u || p == 13u || p == 14u) && mlf_rng_unif(rng) < c * 0.28f) {
                mask |= MLF_DRUM_BIT_KICK;
            }
            if (c > 0.45f && euclid_hit(p, euclid_k, 16u, euclid_rot) && mlf_rng_unif(rng) < (c - 0.30f) * 0.55f) {
                mask |= MLF_DRUM_BIT_RIM;
            }
            if (bar == 3u && p >= 13u && mlf_rng_unif(rng) < c * 0.45f) {
                mask |= (p == 15u ? MLF_DRUM_BIT_SNARE : MLF_DRUM_BIT_RIM);
            }
            int dv = (int)(mlf_rng_gauss_approx(rng) * (6.0f + 14.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 40 ? 40 : (nv > 122 ? 122 : nv));
        }

        sc->drums[s].mask = mask;
        sc->drums[s].vel = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro = micro;
    }
    (void)len;
}

static void build_bass_pattern(mlf_scene_t *sc, const mlf_harmony_ctx_t *h, mlf_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;

    for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 28u) base_midi = (uint8_t)(base_midi + 12u);

        bool kick_hit = (sc->drums[s].mask & MLF_DRUM_BIT_KICK) != 0u;
        bool place = false;
        if (p == 0u) place = true;
        else if (kick_hit && mlf_rng_unif(rng) < (0.86f - 0.18f * c)) place = true;
        else if ((p == 6u || p == 10u || p == 14u) && mlf_rng_unif(rng) < (0.18f + 0.42f * c)) place = true;
        else if (style == MLF_STYLE_JAZZ_HOP && (p & 3u) == 0u) place = true;

        if (!place) continue;

        uint8_t note = base_midi;
        bool slide = false;
        uint8_t glen = (p == 0u) ? 4u : 2u;

        if (p == 0u) {
            note = base_midi;
        } else if (p >= 12u && mlf_rng_unif(rng) < 0.35f + 0.42f * c) {
            uint32_t r = mlf_rng_next(rng) % 4u;
            if (r == 0u) note = (uint8_t)(base_midi + 7u);
            else if (r == 1u) note = (uint8_t)(base_midi + 12u);
            else if (r == 2u) note = mlf_quantize_to_scale((uint8_t)(base_midi + 10u), h->root_pc, h->scale);
            else note = mlf_quantize_to_scale((uint8_t)(base_midi + 4u), h->root_pc, h->scale);
            if (mlf_rng_unif(rng) < 0.30f + 0.35f * c) slide = true;
        } else if (mlf_rng_unif(rng) < 0.22f + 0.45f * c) {
            int8_t iv = (mlf_rng_next(rng) & 1u) ? 7 : ((h->bar_qual[bar] == 1u || h->bar_qual[bar] == 2u) ? 4 : 3);
            note = mlf_quantize_to_scale((uint8_t)((int)base_midi + iv), h->root_pc, h->scale);
        }

        if (note > 46u) note = (uint8_t)(note - 12u);
        sc->bass[s].note = note;
        sc->bass[s].vel = (uint8_t)(94u + (p == 0u ? 16u : 0u));
        sc->bass[s].flags = (uint8_t)(1u | (slide ? 2u : 0u) | (p == 0u ? 4u : 0u));
        sc->bass[s].gate_len = glen;
    }
}

static void build_chord_pattern(mlf_scene_t *sc, const mlf_harmony_ctx_t *h, mlf_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->chord, 0, sizeof(sc->chord));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mlf_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot); /* C3..B3 */

        /* Smooth L1 voice-leading: alternate Bill Evans Rootless Type A/B across bars */
        uint8_t voicing = MLF_VOIC_MIN9_A;
        if (qual == 1u) voicing = (bar & 1u) ? MLF_VOIC_MAJ9_B : MLF_VOIC_MAJ9_A;
        else if (qual == 2u) voicing = MLF_VOIC_DOM9;
        else if (qual == 3u) voicing = MLF_VOIC_SUS2;
        else voicing = (bar & 1u) ? MLF_VOIC_MIN9_B : MLF_VOIC_MIN9_A;
        if ((style == MLF_STYLE_JAZZ_HOP || style == MLF_STYLE_RAINY_LOFI) && bar == 2u && c > 0.25f) voicing = MLF_VOIC_QUARTAL;

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            uint8_t glen = 6u;

            if (style == MLF_STYLE_MIDNIGHT_DUB) {
                if (arch == 0u)      hit = (p == 2u || p == 10u) || (p == 6u && mlf_rng_unif(rng) < 0.45f + 0.30f * c);
                else if (arch == 1u) hit = (p == 2u || p == 6u || p == 10u || p == 14u);
                else if (arch == 2u) hit = (p == 0u || p == 6u || p == 14u);
                else                 hit = (p == 4u || p == 10u);
                glen = 2u;
            } else if (style == MLF_STYLE_COZY_TAPE || style == MLF_STYLE_STUDY_CHILL) {
                if (arch == 0u)      { hit = (p == 0u) || (p == 10u && mlf_rng_unif(rng) < 0.65f + 0.25f * c); glen = (p == 0u) ? 8u : 5u; }
                else if (arch == 1u) { hit = (p == 0u || p == 8u); glen = 7u; }
                else if (arch == 2u) { hit = (p == 0u || (p == 14u && (bar & 1u))); glen = (p == 0u) ? 10u : 2u; }
                else                 { hit = (p == 0u || p == 6u || p == 12u); glen = 4u; }
            } else { /* RAINY LOFI / JAZZ HOP / DUSTY BOOM */
                if (arch == 0u)      { hit = (p == 0u || p == 10u || (p == 14u && (bar & 1u))); glen = (p == 0u) ? 6u : 3u; }
                else if (arch == 1u) { hit = ((bar & 1u) == 0u) ? (p == 0u || p == 6u) : (p == 2u || p == 10u); glen = 4u; }
                else if (arch == 2u) { hit = (p == 0u || p == 4u || p == 11u); glen = 3u; }
                else                 { hit = (p == 0u || p == 7u || p == 12u); glen = 5u; }
            }

            if (!hit && (p == 14u) && mlf_rng_unif(rng) < c * 0.28f) {
                hit = true;
                glen = 2u;
            }

            if (hit) {
                sc->chord[s].note = root_midi;
                sc->chord[s].vel = (uint8_t)(76u + (p == 0u ? 14u : 0u));
                sc->chord[s].flags = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
                sc->chord[s].gate_len = glen;
            }
        }
    }
}

static void build_lead_pattern(mlf_scene_t *sc, const mlf_harmony_ctx_t *h, mlf_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->lead, 0, sizeof(sc->lead));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MLF_SCALE_COUNT];
    uint8_t arch = (uint8_t)(mlf_rng_next(rng) % 4u);

    int8_t motif_deg[6];
    motif_deg[0] = (int8_t)(mlf_rng_next(rng) % slen);
    for (int i = 1; i < 6; ++i) {
        int step = (int)(mlf_rng_next(rng) % 5u) - 2;
        if (arch == 1u) step = (step <= 0) ? -1 : -2; /* dreamy descending bell cascade */
        if (step == 0) step = (mlf_rng_next(rng) & 1u) ? 1 : -1;
        int d = (int)motif_deg[i - 1] + step;
        while (d < 0) d += (int)slen;
        motif_deg[i] = (int8_t)(d % (int)slen);
    }

    uint8_t phrase_steps[6] = { 2u, 6u, 10u, 14u, 4u, 12u };
    uint8_t n_pts = 4u;
    if (arch == 0u)      { phrase_steps[0]=2u; phrase_steps[1]=6u; phrase_steps[2]=10u; phrase_steps[3]=14u; n_pts=4u; }
    else if (arch == 1u) { phrase_steps[0]=3u; phrase_steps[1]=7u; phrase_steps[2]=11u; phrase_steps[3]=15u; n_pts=4u; }
    else if (arch == 2u) { phrase_steps[0]=0u; phrase_steps[1]=3u; phrase_steps[2]=6u;  phrase_steps[3]=10u; phrase_steps[4]=13u; n_pts=5u; }
    else                 { phrase_steps[0]=4u; phrase_steps[1]=8u; phrase_steps[2]=12u; n_pts=3u; }
    if (style == MLF_STYLE_JAZZ_HOP && arch == 2u) { phrase_steps[5]=15u; n_pts=6u; }

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        bool answer_bar = (bar == 1u || bar == 3u);

        for (uint8_t i = 0u; i < n_pts; ++i) {
            float prob = (i == 0u) ? 0.74f : (0.42f + 0.42f * c);
            if (mlf_rng_unif(rng) > prob) continue;

            uint8_t p = phrase_steps[i];
            uint8_t s = (uint8_t)(bar * 16u + p);
            int m_idx = answer_bar ? ((int)n_pts - 1 - (int)i) : (int)i;
            if (m_idx < 0) m_idx = 0;
            uint8_t deg = (uint8_t)((motif_deg[m_idx % 6] + (bar == 2u ? 2 : 0)) % slen);
            uint8_t iv = k_scale_deg[h->scale % MLF_SCALE_COUNT][deg];
            uint8_t note = (uint8_t)(72u + ((h->root_pc + iv) % 12u));
            if (answer_bar && mlf_rng_unif(rng) < 0.38f + 0.25f * c) note = (uint8_t)(note + 12u);

            if (bar == 3u && i + 1u == n_pts) {
                note = (uint8_t)(72u + ((h->root_pc + ((mlf_rng_next(rng) & 1u) ? 0u : 7u)) % 12u));
            }

            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note > 96u) note = (uint8_t)(note - 12u);

            bool slide = (i > 0u) && (mlf_rng_unif(rng) < 0.45f);
            sc->lead[s].note = note;
            sc->lead[s].vel = (uint8_t)(72u + (i == 0u ? 16u : 0u));
            sc->lead[s].flags = (uint8_t)(1u | (slide ? 2u : 0u));
            sc->lead[s].gate_len = (arch == 3u) ? 6u : 4u;
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mlf_gen_full_beat(mlf_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) {
        proj->style = (uint8_t)(mlf_rng_next(rng) % MLF_STYLE_COUNT);
    }
    mlf_style_t st = (mlf_style_t)(proj->style % MLF_STYLE_COUNT);

    static const uint8_t k_lofi_roots[8] = { 0u, 2u, 3u, 5u, 7u, 8u, 9u, 10u };
    proj->root_pc = k_lofi_roots[mlf_rng_next(rng) % 8u];

    switch (st) {
    case MLF_STYLE_RAINY_LOFI:   proj->scale = (mlf_rng_next(rng) & 1u) ? MLF_SCALE_MAJOR : MLF_SCALE_DORIAN; break;
    case MLF_STYLE_JAZZ_HOP:     proj->scale = (c > 0.60f) ? MLF_SCALE_YO_QUARTAL : MLF_SCALE_DORIAN; break;
    case MLF_STYLE_COZY_TAPE:    proj->scale = (mlf_rng_next(rng) & 1u) ? MLF_SCALE_LYDIAN : MLF_SCALE_MAJOR; break;
    case MLF_STYLE_STUDY_CHILL:  proj->scale = (c > 0.55f) ? MLF_SCALE_PENT_MAJ : MLF_SCALE_MAJOR; break;
    case MLF_STYLE_DUSTY_BOOM:   proj->scale = MLF_SCALE_AEOLIAN; break;
    default:                     proj->scale = MLF_SCALE_DORIAN; break;
    }

    /* Authentic Lo-Fi tempo & laid-back swing (58-64%) */
    switch (st) {
    case MLF_STYLE_RAINY_LOFI:   proj->bpm = (uint16_t)(76u + (mlf_rng_next(rng) % 5u)); proj->swing = 61u; break;
    case MLF_STYLE_JAZZ_HOP:     proj->bpm = (uint16_t)(84u + (mlf_rng_next(rng) % 5u)); proj->swing = 62u; break;
    case MLF_STYLE_COZY_TAPE:    proj->bpm = (uint16_t)(72u + (mlf_rng_next(rng) % 5u)); proj->swing = 63u; break;
    case MLF_STYLE_STUDY_CHILL:  proj->bpm = (uint16_t)(80u + (mlf_rng_next(rng) % 5u)); proj->swing = 60u; break;
    case MLF_STYLE_DUSTY_BOOM:   proj->bpm = (uint16_t)(86u + (mlf_rng_next(rng) % 5u)); proj->swing = 61u; break;
    default:                     proj->bpm = (uint16_t)(78u + (mlf_rng_next(rng) % 5u)); proj->swing = 58u; break;
    }

    mlf_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale = proj->scale;
    const mlf_prog_t *pr = &k_progs[st][mlf_rng_next(rng) % 6u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b] = pr->qual[b];
    }

    static const uint8_t k_style_presets[MLF_STYLE_COUNT][4] = {
        { MLF_KIT_RAINY_ROOM,  MLF_BASS_TAPE_SUB,    MLF_CHORD_DUSTY_TINE,  MLF_LEAD_TAPE_FLUTE  },
        { MLF_KIT_VINYL_BRUSH, MLF_BASS_UPRIGHT_WRM, MLF_CHORD_CASSETTE_EP, MLF_LEAD_SOFT_WHISTL },
        { MLF_KIT_TAPE_CRUNCH, MLF_BASS_VHS_BASS,    MLF_CHORD_WARM_FELT,   MLF_LEAD_MUSIC_BOX   },
        { MLF_KIT_COZY_POCKET, MLF_BASS_VELVET_SINE, MLF_CHORD_JAZZ_GUITAR, MLF_LEAD_DREAM_BELL  },
        { MLF_KIT_SP_DUST_12B, MLF_BASS_DUSTY_MOOG,  MLF_CHORD_TAPE_ORGAN,  MLF_LEAD_VINYL_PLUCK },
        { MLF_KIT_LOFI_808,    MLF_BASS_RHODES_LOW,  MLF_CHORD_VHS_PAD,     MLF_LEAD_CLOUD_PAD   }
    };
    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        uint8_t p_id = k_style_presets[st][t];
        if (c > 0.65f && mlf_rng_unif(rng) < (c - 0.5f)) {
            p_id = (uint8_t)(mlf_rng_next(rng) % MLF_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mlf_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    mlf_scene_t *sc = &proj->scenes[proj->active_scene % MLF_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MLF_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_chord_pattern(sc, &h, st, proj->chaos, rng);
    build_lead_pattern(sc, &h, st, proj->chaos, rng);
}

void mlf_gen_vary_track_pattern(mlf_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MLF_NUM_TRACKS;

    mlf_harmony_ctx_t h;
    mlf_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale = h.scale;

    mlf_scene_t *sc = &proj->scenes[proj->active_scene % MLF_NUM_SCENES];
    mlf_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.62f + 0.34f * c;
    mlf_style_t st = (mlf_style_t)(proj->style % MLF_STYLE_COUNT);

    if (track_id == MLF_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MLF_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
            bool anchor = ((s & 15u) == 0u || (s & 15u) == 4u || (s & 15u) == 12u);
            if (mlf_rng_unif(rng) < (anchor ? mut_prob * 0.35f : mut_prob)) {
                sc->drums[s] = candidate.drums[s];
            }
        }
        if (proj->chaos < 85u) sc->drums[0].mask |= MLF_DRUM_BIT_KICK;
    } else if (track_id == MLF_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
            bool existing = (sc->bass[s].flags & 1u) != 0u;
            if (!existing || mlf_rng_unif(rng) < mut_prob) {
                sc->bass[s] = candidate.bass[s];
            } else if (mlf_rng_unif(rng) < 0.35f + 0.35f * c) {
                int8_t shift = (mlf_rng_next(rng) & 1u) ? 7 : ((mlf_rng_next(rng) & 1u) ? 12 : -5);
                int n = (int)sc->bass[s].note + shift;
                while (n < 28) n += 12;
                while (n > 46) n -= 12;
                sc->bass[s].note = mlf_quantize_to_scale((uint8_t)n, h.root_pc, h.scale);
            }
        }
    } else if (track_id == MLF_TRK_CHORD) {
        build_chord_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
            if (mlf_rng_unif(rng) < mut_prob) {
                sc->chord[s] = candidate.chord[s];
            }
        }
    } else {
        build_lead_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MLF_MAX_STEPS; ++s) {
            if (mlf_rng_unif(rng) < mut_prob) {
                sc->lead[s] = candidate.lead[s];
            } else if ((sc->lead[s].flags & 1u) && sc->lead[s].note > 0u) {
                uint8_t bar = (uint8_t)((s / 16u) & 3u);
                sc->lead[s].note = guard_anti_b9(mlf_quantize_to_scale(sc->lead[s].note, h.root_pc, h.scale),
                                                 h.bar_roots[bar], h.bar_qual[bar], h.root_pc, h.scale);
            }
        }
    }
    /* Timbre preset & params strictly untouched! */
}

void mlf_gen_mutate_track_params(mlf_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MLF_NUM_TRACKS;
    mlf_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.40f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mlf_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mlf_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MLF_TRK_DRUMS) ? 22 : 12;
        int hi = (i == 0u && track_id == MLF_TRK_DRUMS) ? 78 : 92;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mlf_gen_new_track_preset(mlf_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MLF_NUM_TRACKS;
    mlf_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur = tc->preset % MLF_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mlf_rng_next(rng) % (MLF_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MLF_NUM_PRESETS);
    tc->preset = next;
    mlf_preset_defaults(track_id, next, tc->p);
    mlf_gen_mutate_track_params(proj, track_id, rng);
}

void mlf_gen_clear_track(mlf_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mlf_scene_t *sc = &proj->scenes[proj->active_scene % MLF_NUM_SCENES];
    switch (track_id % MLF_NUM_TRACKS) {
    case MLF_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MLF_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MLF_TRK_CHORD: memset(sc->chord, 0, sizeof(sc->chord)); break;
    default:            memset(sc->lead,  0, sizeof(sc->lead));  break;
    }
}

/* ==================== COZY LO-FI TAPE AUTO-MIX ARRANGER (6 GLO TAP) ==================== */
/* 16-bar Cozy Tape cycle: PKT -> UDW -> RNY -> RET -> JAZ -> VAR */

const char *mlf_automix_phase_short(uint8_t phase)
{
    static const char *k_ph[6] = { "PKT", "UDW", "RNY", "RET", "JAZ", "VAR" };
    return k_ph[phase % 6u];
}

void mlf_automix_init(mlf_automix_t *am)
{
    if (!am) return;
    memset(am, 0, sizeof(*am));
}

void mlf_automix_set_active(mlf_automix_t *am, mlf_project_t *proj, bool on)
{
    if (!am || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        /* Preserve user's existing beat, mutes & FX as exact starting point! */
        am->bar_count = 0u;
        am->phase = 0u; /* PKT */
        for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
            am->saved_mutes[t] = proj->tracks[t].mute;
            am->saved_volumes[t] = proj->tracks[t].volume;
            am->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 80u;
        }
        am->saved_flt_mix   = proj->fx.flt_mix;
        am->saved_flt_cut   = proj->fx.flt_cutoff;
        am->saved_dly_mix   = proj->fx.dly_mix;
        am->saved_dly_fb    = proj->fx.dly_fb;
        am->saved_rev_mix   = proj->fx.rev_mix;
        am->saved_rev_decay = proj->fx.rev_decay;
        am->has_snapshot = true;
    } else if (am->has_snapshot) {
        for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = am->saved_mutes[t];
            proj->tracks[t].volume = am->saved_volumes[t];
        }
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        proj->fx.dly_mix    = am->saved_dly_mix;
        proj->fx.dly_fb     = am->saved_dly_fb;
        proj->fx.rev_mix    = am->saved_rev_mix;
        proj->fx.rev_decay  = am->saved_rev_decay;
        am->has_snapshot = false;
    }
}

void mlf_automix_on_bar(mlf_automix_t *am, mlf_project_t *proj, uint32_t *rng)
{
    if (!am || !proj || !rng || !proj->auto_mode) return;
    am->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = am->bar_count & 15u; /* 16-bar Cozy Tape cycle */

    if (cycle == 0u) {
        /* Bar 1: PKT — Full Cozy Lo-Fi Pocket (bring all tracks cleanly in) */
        am->phase = 0u; /* PKT */
        for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            proj->tracks[t].volume = am->target_volumes[t];
        }
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        proj->fx.dly_mix    = am->saved_dly_mix;
        proj->fx.dly_fb     = am->saved_dly_fb;
        proj->fx.rev_mix    = am->saved_rev_mix;
        proj->fx.rev_decay  = am->saved_rev_decay;
    } else if (cycle == 3u) {
        /* Bar 4: UDW — Underwater LPF dip (classic muffled lo-fi tape filter!) */
        am->phase = 1u; /* UDW */
        proj->fx.flt_mix    = (uint8_t)(58u + (uint8_t)(c * 28.0f));
        proj->fx.flt_cutoff = (uint8_t)(24u - (uint8_t)(c * 8.0f));
    } else if (cycle == 4u || cycle == 5u) {
        /* Bars 5-6: RNY — Intimate 2-Bar Rainy Breakdown (drop Drums+Bass; Chords + Texture breathe in warm wash!) */
        am->phase = 2u; /* RNY */
        proj->tracks[MLF_TRK_DRUMS].mute = 1u;
        proj->tracks[MLF_TRK_BASS].mute  = 1u;
        proj->tracks[MLF_TRK_CHORD].mute = 0u;
        proj->tracks[MLF_TRK_LEAD].mute  = 0u;
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        uint8_t rmix = (uint8_t)(am->saved_rev_mix + 18u + (uint8_t)(c * 16.0f));
        proj->fx.rev_mix   = (rmix > 65u) ? 65u : rmix;
        proj->fx.rev_decay = (uint8_t)(64u + (uint8_t)(c * 18.0f));
        proj->fx.dly_mix   = (uint8_t)(20u + (uint8_t)(c * 22.0f));
        proj->fx.dly_fb    = (uint8_t)(40u + (uint8_t)(c * 20.0f));
    } else if (cycle == 6u) {
        /* Bar 7: RET — Warm Pumping Return of Kick + Bass! */
        am->phase = 3u; /* RET */
        for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            proj->tracks[t].volume = am->target_volumes[t];
        }
        proj->fx.dly_mix   = am->saved_dly_mix;
        proj->fx.dly_fb    = am->saved_dly_fb;
        proj->fx.rev_mix   = am->saved_rev_mix;
        proj->fx.rev_decay = am->saved_rev_decay;
    } else if (cycle == 8u) {
        /* Bar 9: JAZ — Gentle CAOS-scaled jazz chord or melody drift */
        am->phase = 4u; /* JAZ */
        for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) proj->tracks[t].mute = 0u;
        if (mlf_rng_unif(rng) < 0.45f + 0.50f * c) {
            uint8_t t = (mlf_rng_next(rng) & 1u) ? MLF_TRK_CHORD : MLF_TRK_LEAD;
            mlf_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 11u) {
        /* Bar 12: UDW — Secondary warm underwater LPF + soft tape echo wash */
        am->phase = 1u; /* UDW */
        if (c > 0.12f) {
            proj->fx.flt_mix    = (uint8_t)(48u + (uint8_t)(c * 32.0f));
            proj->fx.flt_cutoff = 22u;
            proj->fx.dly_mix    = (uint8_t)(22u + (uint8_t)(c * 26.0f));
            proj->fx.dly_fb     = (uint8_t)(42u + (uint8_t)(c * 22.0f));
        }
    } else if (cycle == 12u) {
        /* Bar 13: VAR — Clean return + subtle CAOS-scaled timbre warmth drift */
        am->phase = 5u; /* VAR */
        proj->fx.flt_mix    = am->saved_flt_mix;
        proj->fx.flt_cutoff = am->saved_flt_cut;
        proj->fx.dly_mix    = am->saved_dly_mix;
        proj->fx.dly_fb     = am->saved_dly_fb;
        if (c > 0.15f && mlf_rng_unif(rng) < 0.45f + 0.50f * c) {
            uint8_t t = (uint8_t)(1u + (mlf_rng_next(rng) % 3u));
            mlf_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        /* Bar 16: UDW — Turnaround underwater dip + gentle drum pickup before Bar 1 PKT */
        am->phase = 1u; /* UDW */
        proj->fx.flt_mix    = (uint8_t)(52u + (uint8_t)(c * 30.0f));
        proj->fx.flt_cutoff = 26u;
        if (c > 0.30f && mlf_rng_unif(rng) < c * 0.65f) {
            mlf_gen_vary_track_pattern(proj, MLF_TRK_DRUMS, rng);
        }
    }

    /* Smoothly swell any manually lowered active channel back up to target mix volume */
    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < am->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > am->target_volumes[t]) ? am->target_volumes[t] : next_v;
        }
    }
}
