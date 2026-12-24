#ifndef MD_MODEL_H
#define MD_MODEL_H

#include "md/types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MD_SAVE_MAGIC         0x4D52444Du /* 'MDRM' */
#define MD_FOREIGN_MAGIC_ACID 0x43414E4Du /* 'MNAC' */
#define MD_FOREIGN_MAGIC_LOFI 0x49464C4Du /* 'MLFI' */
#define MD_FORMAT_VERSION     1u

#define MD_MAX_PATTERNS       8u
#define MD_MAX_STEPS          64u
#define MD_SONG_MAX_LEN       32u
#define MD_NUM_KITS           3u /* 0=808 Classic, 1=909 Punch, 2=Hybrid Club */

typedef enum {
    MD_STYLE_ACID_HOUSE = 0,
    MD_STYLE_PROG_HOUSE,
    MD_STYLE_HIPHOP,
    MD_STYLE_BOOM_BAP,
    MD_STYLE_LOFI,
    MD_STYLE_TRANCE,
    MD_STYLE_TECHNO,
    MD_STYLE_DNB,
    MD_STYLE_COUNT
} md_style_t;

/* Compact 2-byte step -> 64 steps * 11 tracks * 2 parts * 8 patterns = 22.5 KiB */
#define MD_STEP_VEL_MASK      0x0Fu /* 0 = rest, 1..15 = velocity 8..127 */
#define MD_STEP_ACCENT        (1u << 4)
#define MD_STEP_FLAM          (1u << 5)
#define MD_STEP_SEND_DLY      (1u << 6)
#define MD_STEP_SEND_REV      (1u << 7)

/* ratch_prob byte: bits 0..1 = ratchet (0:1x, 1:2x, 2:4x, 3:8x),
 *                  bits 2..5 = prob (0..10 -> 0..100%; 10..15 = 100%),
 *                  bits 6..7 = cond (0:ALWAYS, 1:1:2, 2:2:2, 3:FILL) */
typedef struct {
    uint8_t vel_flags;
    uint8_t ratch_prob;
} md_step_t;

static inline uint8_t md_step_vel(md_step_t s)
{
    uint8_t v = (uint8_t)(s.vel_flags & MD_STEP_VEL_MASK);
    if (v == 0u) return 0u;
    uint8_t out = (uint8_t)(v * 8u + 7u);
    return (out > 127u) ? 127u : out;
}

static inline md_step_t md_make_step(uint8_t vel_0_127, uint8_t flags, uint8_t ratchet_1248, uint8_t prob_0_100, uint8_t cond)
{
    md_step_t s;
    uint8_t qv = (vel_0_127 == 0u) ? 0u : (uint8_t)((vel_0_127 + 7u) / 8u);
    if (qv > 15u) qv = 15u;
    s.vel_flags = (uint8_t)(qv | (flags & 0xF0u));
    uint8_t rcode = (ratchet_1248 == 8u) ? 3u : ((ratchet_1248 == 4u) ? 2u : ((ratchet_1248 == 2u) ? 1u : 0u));
    uint8_t pcode = (prob_0_100 >= 100u) ? 10u : (uint8_t)(prob_0_100 / 10u);
    s.ratch_prob = (uint8_t)(rcode | (uint8_t)((pcode & 0x0Fu) << 2) | (uint8_t)((cond & 0x03u) << 6));
    return s;
}

static inline uint8_t md_step_ratchet(md_step_t s)
{
    static const uint8_t k_r[4] = { 1u, 2u, 4u, 8u };
    return k_r[s.ratch_prob & 0x03u];
}

static inline uint8_t md_step_prob(md_step_t s)
{
    uint8_t p = (uint8_t)((s.ratch_prob >> 2) & 0x0Fu);
    return (p >= 10u) ? 100u : (uint8_t)(p * 10u);
}

static inline uint8_t md_step_cond(md_step_t s)
{
    return (uint8_t)((s.ratch_prob >> 6) & 0x03u);
}

typedef struct {
    uint8_t   steps;                   /* pattern part length 1..64 */
    uint8_t   scale;                   /* md_scale_mode_t */
    uint8_t   track_len[MD_NUM_TRACKS];/* per-track polymetric length 1..64 */
    uint8_t   reserved[3];
    md_step_t grid[MD_NUM_TRACKS][MD_MAX_STEPS];
} md_part_t;

typedef struct {
    md_part_t parts[2]; /* 0 = A, 1 = B */
} md_pattern_t;

typedef struct {
    uint8_t character;   /* MD_CHAR_808 / 909 / HYBRID */
    uint8_t alt_voice;   /* 0 = primary, 1 = alt (Conga/Claves/Maracas/Ride) */
    uint8_t level;       /* 0..100 */
    int8_t  tune;        /* -24..+24 semitone-ish offset */
    uint8_t decay;       /* 0..100 */
    uint8_t tone;        /* 0..100 (punch / snappy / brightness) */
    int8_t  pan;         /* -50..+50 */
    uint8_t send_delay;  /* 0..100 */
    uint8_t send_reverb; /* 0..100 */
    uint8_t wave_bus;    /* 1 = routed through Wave Designer + Dual Filter */
    uint8_t warm;        /* 0..100 per-instrument analog warmth / saturation (K4) */
    uint8_t preset_idx;  /* 0..5 per-instrument sound preset index (PRESETS knob) */
} md_voice_params_t;

typedef struct {
    uint8_t accent_level;  /* 0..100 */
    uint8_t delay_div;     /* 0:1/16, 1:1/8D, 2:1/8, 3:3/16, 4:1/4 */
    uint8_t delay_fb;      /* 0..90 */
    uint8_t delay_mix;     /* 0..100 */
    uint8_t reverb_decay;  /* 20..90 */
    uint8_t reverb_mix;    /* 0..100 */
    int8_t  wave_attack;   /* -50..+50 transient attack boost/cut */
    int8_t  wave_sustain;  /* -50..+50 transient sustain boost/cut */
    uint8_t filter_mode;   /* 0=OFF, 1=LP, 2=HP */
    uint8_t filter_cutoff; /* 0..100 */
    uint8_t filter_reso;   /* 0..85 */
    uint8_t scatter_type;  /* 0..7 rhythmic slicer pattern */
    uint8_t scatter_depth; /* 0..100 intensity */
    uint8_t master_drive;  /* 0..100 */
    uint8_t filter_mix;    /* 0..100 (0 = auto-bypass!) */
    uint8_t sat_mix;       /* 0..100 (0 = auto-bypass!) */
} md_fx_params_t;

typedef struct {
    uint8_t pattern;
    uint8_t part_mode; /* MD_PART_A / B / AB */
    uint8_t repeats;   /* 1..16 */
} md_song_entry_t;

/* Default LIVE 2x2 vertical chains packed across 11 tracks (4 x 16-bit masks):
 * Chain 1: BD (bit 0)
 * Chain 2: SD + CP + RS (bits 1,5,6)
 * Chain 3: LT + MT + HT (bits 2,3,4)
 * Chain 4: CH + OH + CY + CB (bits 7,8,9,10) */
#define MD_LIVE_CHAIN0_DEFAULT (1u << 0)
#define MD_LIVE_CHAIN1_DEFAULT ((1u << 1) | (1u << 5) | (1u << 6))
#define MD_LIVE_CHAIN2_DEFAULT ((1u << 2) | (1u << 3) | (1u << 4))
#define MD_LIVE_CHAIN3_DEFAULT ((1u << 7) | (1u << 8) | (1u << 9) | (1u << 10))

typedef struct {
    uint32_t          magic;
    uint16_t          format_version;
    uint16_t          flags;

    uint16_t          bpm;             /* 30..300 */
    uint8_t           swing;           /* 50..75 (%) */
    uint8_t           active_pattern;  /* 0..7 */
    uint8_t           part_mode;       /* MD_PART_A / B / AB */
    uint8_t           active_kit;      /* 0..2 */
    uint8_t           song_mode;
    uint8_t           song_len;
    uint8_t           midi_clock_mode; /* 0=INT, 1=OUT, 2=IN_USB, 3=IN_TRS */
    uint8_t           midi_channel;    /* 0..15 (default 9 = ch 10) */
    uint16_t          mute_mask;       /* 11-bit mute mask */
    uint16_t          solo_mask;       /* 11-bit solo mask */
    uint16_t          live_groups[4];  /* 4 LIVE vertical chains (11-bit masks) */
    uint8_t           chop_mix[4];     /* 4-group CHOP send 0..100: 0=KICK, 1=SD/CP, 2=HATS, 3=PERC */
    uint8_t           chaos;           /* 0..100 Auto-Mix chaos & morph intensity */
    uint8_t           auto_mix;        /* 0=OFF, 1=ON 16-bar Club Drum Machine Auto-Mix */
    uint8_t           style;           /* md_style_t 0..7 */
    uint8_t           crazy_hats;      /* 0..100 curated hat pattern randomization */
    uint8_t           crazy_kicks;     /* 0..100 curated kick pattern randomization */
    uint8_t           density;         /* 10..100 overall beat density */

    md_voice_params_t voices[MD_NUM_TRACKS];
    md_fx_params_t    fx;
    md_song_entry_t   song[MD_SONG_MAX_LEN];
    md_pattern_t      patterns[MD_MAX_PATTERNS];
} md_project_t;

void        md_project_init_defaults(md_project_t *proj);
void        md_project_apply_kit(md_project_t *proj, uint8_t kit_id);
const char *md_kit_name(uint8_t kit_id);
const char *md_style_name(uint8_t style_id);
const char *md_track_name(uint8_t trk, bool alt);
const char *md_pattern_preset_name(uint8_t pat_idx);

/* Pattern utilities (rotate, copy A->B, double 16->32, clear) */
void md_part_rotate(md_part_t *part, uint8_t trk, int dir);
void md_part_copy(md_part_t *dst, const md_part_t *src);
void md_part_double(md_part_t *part);
void md_part_clear(md_part_t *part, uint8_t trk_or_255_all);

#ifdef __cplusplus
}
#endif

#endif /* MD_MODEL_H */
