#ifndef MLF_TYPES_H
#define MLF_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MLF_VERSION_STRING    "2.0.0"
#define MLF_ABOUT_AUTHOR      "PROJETO PRIMATA AUDIOTECH"
#define MLF_ABOUT_TAGLINE     "COZY 4-TRK LO-FI + CHOP"
#define MLF_ABOUT_PROJECT_URL "https://audiotech.projetoprimata.com/moonlofi/"

/* Product & Storage Identity (FM-1_702, isolated slot 0x0B1000..0x0C3000, 2 x 36 KiB) */
#define MLF_PROJECT_MAGIC     0x49464C4Du /* 'MLFI' */
#define MLF_FORMAT_VERSION    2u
#define MLF_FOREIGN_MNAC      0x43414E4Du /* MoonAcid */
#define MLF_FOREIGN_MDRM      0x4D52444Du /* MoonDrum */
#define MLF_FOREIGN_MHOP      0x504F484Du /* MoonHop  */

#define MLF_DEFAULT_SAMPLE_RATE 44118u
#define MLF_NUM_TRACKS          4u
#define MLF_MAX_STEPS           64u
#define MLF_NUM_PRESETS         18u
#define MLF_NUM_DRUM_VOICES     6u
#define MLF_CHORD_POLY          3u
#define MLF_LEAD_POLY           2u
#define MLF_NUM_SCENES          4u
#define MLF_NUM_FX              4u

/* Track indices (fixed 4-track Cozy Lo-Fi architecture) */
typedef enum {
    MLF_TRK_DRUMS = 0, /* Track 1: Dusty Vinyl / Tape Drum Kits */
    MLF_TRK_BASS  = 1, /* Track 2: Warm Round Lo-Fi Bass (strict mono <120 Hz) */
    MLF_TRK_CHORD = 2, /* Track 3: 3-Voice Cozy Jazz Chords / Keys (HPF >=145 Hz) */
    MLF_TRK_LEAD  = 3  /* Track 4: 2-Voice Melodic Lo-Fi Lead / Texture (HPF >=260 Hz) */
} mlf_track_id_t;

/* Track 1: 6 Dusty Vinyl / Tape Drum Kits */
typedef enum {
    MLF_KIT_SP_DUST_12B = 0,
    MLF_KIT_RAINY_ROOM,
    MLF_KIT_VINYL_BRUSH,
    MLF_KIT_TAPE_CRUNCH,
    MLF_KIT_COZY_POCKET,
    MLF_KIT_LOFI_808
} mlf_drum_kit_t;

/* Track 2: 6 Warm Round Lo-Fi Bass Presets */
typedef enum {
    MLF_BASS_UPRIGHT_WRM = 0,
    MLF_BASS_TAPE_SUB,
    MLF_BASS_DUSTY_MOOG,
    MLF_BASS_VELVET_SINE,
    MLF_BASS_RHODES_LOW,
    MLF_BASS_VHS_BASS
} mlf_bass_preset_t;

/* Track 3: 6 Cozy Jazz Chords / Keys Presets */
typedef enum {
    MLF_CHORD_DUSTY_TINE = 0,
    MLF_CHORD_CASSETTE_EP,
    MLF_CHORD_WARM_FELT,
    MLF_CHORD_TAPE_ORGAN,
    MLF_CHORD_VHS_PAD,
    MLF_CHORD_JAZZ_GUITAR
} mlf_chord_preset_t;

/* Track 4: 6 Melodic Lo-Fi Lead / Texture Presets */
typedef enum {
    MLF_LEAD_TAPE_FLUTE = 0,
    MLF_LEAD_MUSIC_BOX,
    MLF_LEAD_DREAM_BELL,
    MLF_LEAD_SOFT_WHISTL,
    MLF_LEAD_VINYL_PLUCK,
    MLF_LEAD_CLOUD_PAD
} mlf_lead_preset_t;

/* Lo-Fi Style Profiles (for CAOS generator & Cozy Tape Auto-Mix) */
typedef enum {
    MLF_STYLE_RAINY_LOFI = 0,   /* 78 BPM Rainy Midnight Lo-Fi */
    MLF_STYLE_JAZZ_HOP,         /* 86 BPM Smooth Jazz-Hop */
    MLF_STYLE_COZY_TAPE,        /* 74 BPM Warm Cassette Drift */
    MLF_STYLE_STUDY_CHILL,      /* 82 BPM Cozy Study Chill */
    MLF_STYLE_DUSTY_BOOM,       /* 88 BPM Dusty Boom-Bap Pocket */
    MLF_STYLE_MIDNIGHT_DUB,     /* 80 BPM Late-Night Dub Lo-Fi */
    MLF_STYLE_COUNT
} mlf_style_t;

/* Lo-Fi & Jazz Scales */
typedef enum {
    MLF_SCALE_MAJOR = 0,       /* Warm Maj7 / Maj9 Lo-Fi */
    MLF_SCALE_DORIAN,          /* Jazz-Hop ii-V-i minor */
    MLF_SCALE_AEOLIAN,         /* Rainy midnight minor */
    MLF_SCALE_LYDIAN,          /* Dreamy Maj7#11 study chill */
    MLF_SCALE_MIXOLYDIAN,      /* Soulful warm dominant */
    MLF_SCALE_PENT_MAJ,        /* Nostalgic pentatonic hooks */
    MLF_SCALE_YO_QUARTAL,      /* Open quartal jazz */
    MLF_SCALE_COUNT
} mlf_scale_t;

/* Drum piece bitmask in a Drum step */
#define MLF_DRUM_BIT_KICK   (1u << 0)
#define MLF_DRUM_BIT_SNARE  (1u << 1)
#define MLF_DRUM_BIT_CLAP   (1u << 2)
#define MLF_DRUM_BIT_CH     (1u << 3)
#define MLF_DRUM_BIT_OH     (1u << 4)
#define MLF_DRUM_BIT_RIM    (1u << 5)

/* Compact step representations */
typedef struct {
    uint8_t mask;        /* Bitmask MLF_DRUM_BIT_* */
    uint8_t vel;         /* Base velocity 0..127 */
    uint8_t accent_mask; /* Accent bits per piece */
    int8_t  micro;       /* Micro-timing offset */
} mlf_drum_step_t; /* 4 bytes */

typedef struct {
    uint8_t note;        /* Primary MIDI note (0 = rest) */
    uint8_t vel;         /* Velocity 0..127 */
    uint8_t flags;       /* bit0: gate, bit1: slide/legato, bit2: accent, bits4..7: voicing (Track 3) */
    uint8_t gate_len;    /* Gate length in 16th steps (1..16) */
} mlf_mel_step_t; /* 4 bytes */

/* Cozy Jazz chord voicings packed into flags bits 4..7 for Track 3 (3-voice rootless/quartal) */
typedef enum {
    MLF_VOIC_SINGLE = 0,
    MLF_VOIC_MIN9_A,     /* Bill Evans Rootless Type A: b3, 5, b7 */
    MLF_VOIC_MIN9_B,     /* Bill Evans Rootless Type B: b7, 9, b3 */
    MLF_VOIC_MAJ9_A,     /* Maj9 Rootless Type A: 3, 5, 7 */
    MLF_VOIC_MAJ9_B,     /* Maj9 Rootless Type B: 7, 9, 3 */
    MLF_VOIC_DOM9,       /* Dom9: 3, b7, 9 */
    MLF_VOIC_QUARTAL,    /* Quartal: 1, 4, b7 */
    MLF_VOIC_SUS2        /* Dreamy Sus2: 1, 2, 5 */
} mlf_chord_voicing_t;

/* Per-track timbre + mixer settings */
typedef struct {
    uint8_t preset;      /* 0..5 */
    uint8_t p[4];        /* 4 adjustable timbre macros (0..100) */
    uint8_t volume;      /* 0..100 */
    int8_t  pan;         /* -50..+50 (Bass strictly mono below 120 Hz) */
    uint8_t mute;        /* 0 or 1 */
    uint8_t solo;        /* 0 or 1 */
    uint8_t length;      /* Discrete lengths: 4, 8, 12, 16, 24, 32, 64 */
    uint8_t chop_mix;    /* 0..100%: routing into 27-key CHOP remix bus */
    uint8_t reserved[1];
} mlf_track_cfg_t; /* 12 bytes */

/* Global 4-FX configuration (5th FX page is a 4-knob Mix panel with real auto-bypass at 0%) */
typedef struct {
    /* FX 0: Global Filter (bipolar LP/HP underwater/DJ filter) */
    uint8_t flt_cutoff;  /* 0..100 (50 = neutral, <50 LP, >50 HP) */
    uint8_t flt_res;     /* 0..100 */
    uint8_t flt_tone;    /* 0..100 */
    uint8_t flt_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 1: Global Tape / Vinyl Saturation */
    uint8_t sat_drive;   /* 0..100 */
    uint8_t sat_mode;    /* 0=TAPE, 1=12-B, 2=VINYL */
    uint8_t sat_color;   /* 0..100 (LPF warmth) */
    uint8_t sat_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 2: Global Synced Tape Delay */
    uint8_t dly_div;     /* 0=1/16, 1=1/8, 2=3/16, 3=1/4, 4=1/8D */
    uint8_t dly_fb;      /* 0..88 (%) */
    uint8_t dly_tone;    /* 0..100 */
    uint8_t dly_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 3: Global Warm Room Reverb (2:1 decimated 4x4 FDN) */
    uint8_t rev_decay;   /* 0..100 */
    uint8_t rev_damp;    /* 0..100 */
    uint8_t rev_size;    /* 0..100 */
    uint8_t rev_mix;     /* 0..100 (0 = auto-bypass OFF) */
} mlf_fx_cfg_t; /* 16 bytes */

/* One complete 4-track pattern scene (64 steps max per track) */
typedef struct {
    mlf_drum_step_t drums[MLF_MAX_STEPS]; /* 256 B */
    mlf_mel_step_t  bass[MLF_MAX_STEPS];  /* 256 B */
    mlf_mel_step_t  chord[MLF_MAX_STEPS]; /* 256 B */
    mlf_mel_step_t  lead[MLF_MAX_STEPS];  /* 256 B */
} mlf_scene_t; /* 1024 B */

/* Complete persistent project (fits easily inside 36 KiB Flash slot!) */
typedef struct {
    uint32_t        magic;
    uint16_t        version;
    uint16_t        bpm;          /* 60..140 BPM (Lo-Fi sweet spot 70..94) */
    uint8_t         swing;        /* 50..75 % (laid-back Dilla swing 58..64%) */
    uint8_t         chaos;        /* 0..100 % (CAOS generative novelty dial) */
    uint8_t         style;        /* mlf_style_t */
    uint8_t         root_pc;      /* 0..11 (C..B) */
    uint8_t         scale;        /* mlf_scale_t */
    uint8_t         active_scene; /* 0..MLF_NUM_SCENES-1 */
    uint8_t         auto_mode;    /* 0 or 1 (6 GLO quick tap: Cozy Tape Auto-Mix) */
    uint8_t         sidechain;    /* 0..100 (Kick -> Bass warm breathing) */
    uint32_t        rng_seed;
    mlf_track_cfg_t tracks[MLF_NUM_TRACKS]; /* 48 B */
    mlf_fx_cfg_t    fx;                     /* 16 B */
    mlf_scene_t     scenes[MLF_NUM_SCENES]; /* 4096 B */
} mlf_project_t;

/* Detected live harmony context (computed by mlf_analyze_harmony) */
typedef struct {
    uint8_t root_pc;         /* Detected key root 0..11 */
    uint8_t scale;           /* Detected mlf_scale_t */
    uint8_t bar_roots[4];    /* Detected chord root pitch class per bar (bars 0..3) */
    uint8_t bar_qual[4];     /* 0=minor, 1=major, 2=dom7, 3=sus2 */
    uint8_t confidence;      /* 0..100 */
} mlf_harmony_ctx_t;

/* Canonical panel button IDs (0..13) matching FM-1 hardware matrix */
typedef enum {
    MLF_BTN_OCT_MINUS = 0,  /* Tap: MIXER <-> TRACK or step page / Hold: Save Flash */
    MLF_BTN_OCT_PLUS  = 1,  /* Tap: PLAY / STOP transport */
    MLF_BTN_FX        = 2,  /* 1 FX: 5-page Global FX (1/5..5/5) */
    MLF_BTN_SEL       = 3,  /* 2 SEL: Harmony-locked Pattern variation Track 1 (Drums) */
    MLF_BTN_ENV       = 4,  /* 3 ENV: Harmony-locked Pattern variation Track 2 (Bass) */
    MLF_BTN_LFO       = 5,  /* 4 LFO: Harmony-locked Pattern variation Track 3 (Chords) */
    MLF_BTN_EDIT      = 6,  /* 5 EDIT: Harmony-locked Pattern variation Track 4 (Lead) */
    MLF_BTN_GLO       = 7,  /* 6 GLO: Tap Cozy Tape Auto-Mix / Hold New Full Lo-Fi Beat */
    MLF_BTN_HOME      = 8,  /* 7 HOME: Tap Live 4-Track Mixer / Hold MAIN */
    MLF_BTN_SAVE      = 9,  /* 8 SAVE: Track 1 Timbre (Tap Morph CAOS / Hold New Preset) */
    MLF_BTN_ARP       = 10, /* 9 ARP: Track 2 Timbre (Tap Morph CAOS / Hold New Preset) */
    MLF_BTN_SEQ       = 11, /* 10 SEQ: Track 3 Timbre (Tap Morph CAOS / Hold New Preset) */
    MLF_BTN_PLAY      = 12, /* 11 PLAY: Track 4 Timbre (Tap Morph CAOS / Hold New Preset) */
    MLF_BTN_REC       = 13, /* 12 REC: Tap CHOP_FX Mixer / Hold ALL 4 Tracks 100% CHOP */
    MLF_BTN_COUNT     = 14
} mlf_btn_t;

/* Canonical physical FM-1 encoder IDs */
typedef enum {
    MLF_ENC_K1        = 0,
    MLF_ENC_K2        = 1,
    MLF_ENC_K3        = 2,
    MLF_ENC_K4        = 3,
    MLF_ENC_ALGORITHM = 4,
    MLF_ENC_PRESETS   = 5,
    MLF_ENC_SELECT    = 6,
    MLF_ENC_COUNT     = 7
} mlf_enc_t;

/* Valid discrete loop lengths: 4, 8, 12, 16, 24, 32, 64 */
#define MLF_NUM_STEP_LENGTHS 7u
static const uint8_t k_mlf_step_lengths[MLF_NUM_STEP_LENGTHS] = {
    4u, 8u, 12u, 16u, 24u, 32u, 64u
};

#ifdef __cplusplus
}
#endif

#endif /* MLF_TYPES_H */
