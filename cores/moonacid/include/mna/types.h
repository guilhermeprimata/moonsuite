#ifndef MNA_TYPES_H
#define MNA_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_VERSION_MAJOR 2u
#define MNA_VERSION_MINOR 0u
#define MNA_VERSION_PATCH 0u
#define MNA_VERSION_STRING "2.0.0"

#define MNA_DEFAULT_SAMPLE_RATE 44118u
#define MNA_DEFAULT_BLOCK_SIZE  128u

/* Product & Flash Storage Identity (FM-1_701, isolated 0x097000..0x0B1000, 2x52 KiB) */
#define MNA_PROJECT_MAGIC      0x43414E4Du /* 'MNAC' */
#define MNA_SAVE_MAGIC         MNA_PROJECT_MAGIC
#define MNA_FORMAT_VERSION     2u
#define MNA_FOREIGN_MAGIC_LOFI 0x49464C4Du /* 'MLFI' */
#define MNA_FOREIGN_MAGIC_MLOF 0x464F4C4Du /* 'MLOF' */
#define MNA_FOREIGN_MAGIC_DRUM 0x4D52444Du /* 'MDRM' */
#define MNA_FOREIGN_MAGIC_MHOP 0x504F484Du /* 'MHOP' */

#define MNA_NUM_TRACKS       4u
#define MNA_MAX_STEPS        64u
#define MNA_NUM_PRESETS      18u
#define MNA_NUM_DRUM_VOICES  6u
#define MNA_RAVE_POLY        2u
#define MNA_NUM_SCENES       4u
#define MNA_NUM_FX           4u

/* Fixed 4-Track Unified Acid Architecture */
typedef enum {
    MNA_TRK_DRUMS   = 0, /* Track 1: Acid Techno/House 808/909 6-Piece Drum Kit */
    MNA_TRK_ACID_A  = 1, /* Track 2: Primary ZDF Diode-Ladder Acid Bassline (mono <120 Hz) */
    MNA_TRK_ACID_B  = 2, /* Track 3: Counter-Acid Line (Diode-Ladder, HPF >=130 Hz, stereo) */
    MNA_TRK_RAVE_HI = 3  /* Track 4: 2-Voice Warehouse/Detroit Chords, Stabs, Bells & Arps */
} mna_track_id_t;

/* Track 1: 6 Acid Drum Kits (808/909) */
typedef enum {
    MNA_KIT_909_TECHNO = 0,
    MNA_KIT_808_ELECTRO,
    MNA_KIT_ACID_HOUSE,
    MNA_KIT_RAVE_BREAK,
    MNA_KIT_INDUSTRIAL,
    MNA_KIT_MINIMAL_909
} mna_drum_kit_t;

/* Track 2: 6 ACID A Presets */
typedef enum {
    MNA_ACIDA_CLASSIC_SAW = 0,
    MNA_ACIDA_HOLLOW_SQR,
    MNA_ACIDA_DEVIL_OVRDR,
    MNA_ACIDA_SQUELCH_24D,
    MNA_ACIDA_SUB_ACID,
    MNA_ACIDA_RAVE_RESO
} mna_acida_preset_t;

/* Track 3: 6 ACID B Presets */
typedef enum {
    MNA_ACIDB_UPPER_SAW = 0,
    MNA_ACIDB_LIQUID_SQR,
    MNA_ACIDB_HYPNO_18DB,
    MNA_ACIDB_SCREAM_DIST,
    MNA_ACIDB_SYNC_LEAD,
    MNA_ACIDB_ACID_STAB
} mna_acidb_preset_t;

/* Track 4: 6 RAVE HI Presets */
typedef enum {
    MNA_RAVE_STAB = 0,
    MNA_RAVE_DETROIT_PAD,
    MNA_RAVE_WAREHOUSE,
    MNA_RAVE_LASER_BELL,
    MNA_RAVE_CYBER_ARP,
    MNA_RAVE_NOISE_WASH
} mna_rave_preset_t;

/* 6 Acid Club / Rave Styles */
typedef enum {
    MNA_STYLE_ACID_HOUSE  = 0, /* 126 BPM Classic Acid House */
    MNA_STYLE_TECHNO_909  = 1, /* 134 BPM Driving 909 Acid Techno */
    MNA_STYLE_DETROIT     = 2, /* 128 BPM Detroit Techno & Pads */
    MNA_STYLE_RAVE_92     = 3, /* 140 BPM 92 Warehouse Rave */
    MNA_STYLE_ELECTRO_808 = 4, /* 124 BPM Syncopated 808 Electro */
    MNA_STYLE_HYPNO_MIN   = 5, /* 130 BPM Hypnotic Minimal Polymetric */
    MNA_STYLE_COUNT       = 6
} mna_style_t;

/* 6 Acid Scales */
typedef enum {
    MNA_SCALE_MINOR    = 0, /* Natural Minor */
    MNA_SCALE_PHRYGIAN = 1, /* Dark Acid Phrygian */
    MNA_SCALE_DORIAN   = 2, /* Warehouse / Detroit Dorian */
    MNA_SCALE_MAJOR    = 3, /* Uplifting Rave Major */
    MNA_SCALE_PENTA    = 4, /* Minor Pentatonic Acid */
    MNA_SCALE_HIJAZ    = 5, /* Phrygian Dominant Acid */
    MNA_SCALE_COUNT    = 6
} mna_scale_t;

/* Drum piece bitmask in a Drum step */
#define MNA_DRUM_BIT_KICK   (1u << 0)
#define MNA_DRUM_BIT_SNARE  (1u << 1)
#define MNA_DRUM_BIT_CLAP   (1u << 2)
#define MNA_DRUM_BIT_CH     (1u << 3)
#define MNA_DRUM_BIT_OH     (1u << 4)
#define MNA_DRUM_BIT_RIDE   (1u << 5)

/* Compact step representations (4 bytes each) */
typedef struct {
    uint8_t mask;        /* Bitmask MNA_DRUM_BIT_* */
    uint8_t vel;         /* Base velocity 0..127 */
    uint8_t accent_mask; /* Accent bits per piece */
    int8_t  micro;       /* Micro-timing offset */
} mna_drum_step_t;

/* Melodic / Acid step: flags bit0=gate, bit1=slide (~60ms RC), bit2=accent (sweep cap), bits4..7=chord */
#define MNA_STEP_GATE   (1u << 0)
#define MNA_STEP_SLIDE  (1u << 1)
#define MNA_STEP_ACCENT (1u << 2)

typedef struct {
    uint8_t note;        /* MIDI note (0 = rest) */
    uint8_t vel;         /* Velocity 0..127 */
    uint8_t flags;       /* MNA_STEP_GATE | MNA_STEP_SLIDE | MNA_STEP_ACCENT | (chord << 4) */
    uint8_t gate_len;    /* Gate length in 16th steps (1..16) */
} mna_mel_step_t;

/* Per-track timbre + mixer + CHOP routing settings (12 bytes) */
typedef struct {
    uint8_t preset;      /* 0..5 */
    uint8_t p[4];        /* 4 adjustable timbre macros (0..100) */
    uint8_t volume;      /* 0..100 */
    int8_t  pan;         /* -50..+50 (ACID A always mono below 120 Hz) */
    uint8_t mute;        /* 0 or 1 */
    uint8_t solo;        /* 0 or 1 */
    uint8_t length;      /* Valid discrete values: 4, 8, 12, 16, 24, 32, 64 */
    uint8_t chop_mix;    /* 0..100%: routing amount into 27-key CHOP FX bus */
    uint8_t reserved[1];
} mna_track_cfg_t;

/* Global 4-FX configuration (5th FX page is a 4-knob Mix panel with auto-bypass at 0%) */
typedef struct {
    /* FX 0: Global Filter (bipolar LP/HP DJ filter) */
    uint8_t flt_cutoff;  /* 0..100 (50 = neutral, <50 LP, >50 HP) */
    uint8_t flt_res;     /* 0..100 */
    uint8_t flt_tone;    /* 0..100 (drive/character) */
    uint8_t flt_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 1: Global Saturation / Acid Drive (Tape / 12-Bit / Diode) */
    uint8_t sat_drive;   /* 0..100 */
    uint8_t sat_mode;    /* 0=TAPE, 1=12BIT, 2=DIODE */
    uint8_t sat_color;   /* 0..100 (LPF warmth) */
    uint8_t sat_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 2: Global Synced Stereo Delay */
    uint8_t dly_div;     /* 0=1/16, 1=1/8, 2=3/16, 3=1/4, 4=1/8D */
    uint8_t dly_fb;      /* 0..88 (%) */
    uint8_t dly_tone;    /* 0..100 (LPF damping in feedback) */
    uint8_t dly_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 3: Global Reverb (2:1 decimated 4x4 Hadamard FDN) */
    uint8_t rev_decay;   /* 0..100 */
    uint8_t rev_damp;    /* 0..100 */
    uint8_t rev_size;    /* 0..100 */
    uint8_t rev_mix;     /* 0..100 (0 = auto-bypass OFF) */
} mna_fx_cfg_t;

/* One complete 4-track pattern scene (64 steps max per track = 1024 B) */
typedef struct {
    mna_drum_step_t drums[MNA_MAX_STEPS];
    mna_mel_step_t  acid_a[MNA_MAX_STEPS];
    mna_mel_step_t  acid_b[MNA_MAX_STEPS];
    mna_mel_step_t  rave_hi[MNA_MAX_STEPS];
} mna_scene_t;

/* Complete persistent project (~4.2 KiB -> fits >12x inside MoonAcid's 52 KiB Flash slot!) */
typedef struct {
    uint32_t        magic;
    uint16_t        version;
    uint16_t        bpm;          /* 80..175 BPM */
    uint8_t         swing;        /* 50..75 % */
    uint8_t         chaos;        /* 0..100 % (CAOS generative dial) */
    uint8_t         style;        /* mna_style_t */
    uint8_t         root_pc;      /* 0..11 (C..B) */
    uint8_t         scale;        /* mna_scale_t */
    uint8_t         active_scene; /* 0..MNA_NUM_SCENES-1 */
    uint8_t         auto_mode;    /* 0 or 1 (6 GLO Acid Auto-Mix) */
    uint8_t         sidechain;    /* 0..100 (Kick -> Acid ducking) */
    uint8_t         midi_clk_mode;/* 0=INT, 1=OUT USB, 2=IN USB, 3=IN TRS */
    uint8_t         reserved[3];
    uint32_t        rng_seed;
    mna_track_cfg_t tracks[MNA_NUM_TRACKS];
    mna_fx_cfg_t    fx;
    mna_scene_t     scenes[MNA_NUM_SCENES];
} mna_project_t;

/* Detected live harmony context */
typedef struct {
    uint8_t root_pc;      /* Detected key root 0..11 */
    uint8_t scale;        /* Detected mna_scale_t */
    uint8_t bar_roots[4]; /* Per-bar anchor pitch class */
    uint8_t bar_qual[4];  /* 0=minor, 1=major, 2=dom, 3=sus */
    uint8_t confidence;   /* 0..100 */
} mna_harmony_ctx_t;

/* Canonical physical FM-1 panel button IDs (0..13) */
typedef enum {
    MNA_BTN_OCT_MINUS = 0,  /* Tap: MIXER<->TRACK (or step page) / Hold: Save Flash */
    MNA_BTN_OCT_PLUS  = 1,  /* Tap: PLAY / STOP */
    MNA_BTN_FX        = 2,  /* 1 FX: Global FX 5-page menu */
    MNA_BTN_SEL       = 3,  /* 2 SEL: Harmony-locked Pattern Vary Track 1 (DRUMS) */
    MNA_BTN_ENV       = 4,  /* 3 ENV: Harmony-locked Pattern Vary Track 2 (ACID A) */
    MNA_BTN_LFO       = 5,  /* 4 LFO: Harmony-locked Pattern Vary Track 3 (ACID B) */
    MNA_BTN_EDIT      = 6,  /* 5 EDIT: Harmony-locked Pattern Vary Track 4 (RAVE HI) */
    MNA_BTN_GLO       = 7,  /* 6 GLO: Tap Acid Auto-Mix / Hold New Full Acid Track */
    MNA_BTN_HOME      = 8,  /* 7 HOME: Tap Live 4-Track Mixer / Hold MAIN */
    MNA_BTN_SAVE      = 9,  /* 8 SAVE: Timbre Track 1 (Tap Morph / Hold New Preset) */
    MNA_BTN_ARP       = 10, /* 9 ARP: Timbre Track 2 (Tap Morph / Hold New Preset) */
    MNA_BTN_SEQ       = 11, /* 10 SEQ: Timbre Track 3 (Tap Morph / Hold New Preset) */
    MNA_BTN_PLAY      = 12, /* 11 PLAY: Timbre Track 4 (Tap Morph / Hold New Preset) */
    MNA_BTN_REC       = 13, /* 12 REC: Tap CHOP_FX 4-Track Mixer / Hold ALL 100% CHOP */
    MNA_BTN_COUNT     = 14
} mna_btn_t;

/* Canonical physical FM-1 encoder IDs (0..6) */
typedef enum {
    MNA_ENC_K1        = 0,
    MNA_ENC_K2        = 1,
    MNA_ENC_K3        = 2,
    MNA_ENC_K4        = 3,
    MNA_ENC_ALGORITHM = 4,
    MNA_ENC_PRESETS   = 5,
    MNA_ENC_SELECT    = 6,
    MNA_ENC_COUNT     = 7
} mna_enc_t;

/* Valid discrete Acid loop lengths (supports classic polymetric 12/24/32/64!) */
#define MNA_NUM_STEP_LENGTHS 7u
static const uint8_t k_mna_step_lengths[MNA_NUM_STEP_LENGTHS] = {
    4u, 8u, 12u, 16u, 24u, 32u, 64u
};

#ifdef __cplusplus
}
#endif

#endif /* MNA_TYPES_H */
