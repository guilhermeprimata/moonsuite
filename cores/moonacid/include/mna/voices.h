#ifndef MNA_VOICES_H
#define MNA_VOICES_H

#include "mna/types.h"
#include "mna/acid.h"
#include "mna_dsp_math.h"
#include "mna_filter.h"
#include "mna_env.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== TRACK 1: ACID 808/909 6-PIECE DRUM KIT ==================== */
typedef struct {
    float    sr;
    uint32_t rng;

    /* 1. Kick (strict mono anchor) */
    uint8_t  kick_active;
    float    kick_phase;
    float    kick_amp;
    float    kick_amp_mul;
    float    kick_pitch_env;
    float    kick_pitch_mul;
    float    kick_click_env;
    float    kick_base_hz;
    float    kick_vel;
    float    kick_env_out; /* feeds sidechain ducking + Acid Blob bounce */

    /* 2. Snare */
    uint8_t  snare_active;
    float    snare_p1, snare_p2;
    float    snare_body_env, snare_body_mul;
    float    snare_noise_env, snare_noise_mul;
    float    snare_vel;
    mna_svf_t snare_filt;

    /* 3. Clap (4-burst 10ms envelope + room tail) */
    uint8_t  clap_active;
    uint32_t clap_age;
    float    clap_tail_env, clap_tail_mul;
    float    clap_vel;
    mna_svf_t clap_filt;

    /* 4 & 5. Closed & Open Hi-Hats (6 inharmonic Schmitt oscillators + smooth choke) */
    float    hat_ph[6];
    uint8_t  ch_active, oh_active;
    float    ch_env, ch_mul, ch_vel;
    float    oh_env, oh_mul, oh_vel, oh_choke_mul;
    mna_svf_t     hat_bp;
    mna_onepole_t hat_hp;

    /* 6. Ride / Metallic Rim / Perc */
    uint8_t  ride_active;
    float    ride_p1, ride_p2;
    float    ride_env, ride_mul, ride_vel;
    mna_svf_t ride_filt;

    /* Kit grit & tone shaping */
    mna_onepole_t grit_lp;
    uint8_t       hold_cnt;
    float         hold_l;
} mna_drums_t;

void mna_drums_init(mna_drums_t *d, float sr);
void mna_drums_trigger(mna_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mna_track_cfg_t *cfg);
void mna_drums_process(mna_drums_t *d, const mna_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ==================== TRACK 2 & 3: ACID A (MONO) & ACID B (STEREO HPF) ==================== */
typedef struct {
    mna_acid_voice_t voice;
    mna_onepole_t    hpf_b;     /* >=130 Hz HPF for ACID B so ACID A owns the sub */
    float            stereo_dly[128]; /* tiny ~2.5ms Haas micro-delay for ACID B width */
    uint8_t          dly_w;
    bool             is_acid_b;
    uint8_t          last_preset;
    uint8_t          last_p[4];
    bool             params_synced;
    float            sub_phase; /* optional sub-octave weight for SUB ACID preset */
} mna_acid_track_t;

void mna_acid_track_init(mna_acid_track_t *at, float sr, bool is_acid_b);
void mna_acid_track_sync(mna_acid_track_t *at, const mna_track_cfg_t *cfg);
void mna_acid_track_note_on(mna_acid_track_t *at, uint8_t midi_note, bool accent, bool slide, const mna_track_cfg_t *cfg);
void mna_acid_track_note_off(mna_acid_track_t *at);
void mna_acid_track_process(mna_acid_track_t *at, const mna_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ==================== TRACK 4: RAVE HI (2-VOICE STABS / PADS / BELLS / ARPS) ==================== */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      cur_hz;
    float      target_hz;
    float      ph1, ph2, ph3, mod_ph;
    float      vel;
    mna_adsr_t amp_env;
    mna_adsr_t flt_env;
    mna_svf_t  flt;
} mna_rave_voice_t;

typedef struct {
    float            sr;
    uint32_t         age_ctr;
    uint32_t         rng;
    float            vib_ph;
    mna_rave_voice_t v[MNA_RAVE_POLY];
    mna_onepole_t    hpf_l; /* >=260 Hz HPF keeps mix crystal clear */
    mna_onepole_t    hpf_r;
} mna_rave_hi_t;

void mna_rave_hi_init(mna_rave_hi_t *h, float sr);
void mna_rave_hi_note_on(mna_rave_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mna_track_cfg_t *cfg);
void mna_rave_hi_all_notes_off(mna_rave_hi_t *h);
void mna_rave_hi_process(mna_rave_hi_t *h, const mna_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ==================== CURATED 4 x 6 PRESET METADATA ==================== */
const char *mna_track_name(uint8_t track_id);
const char *mna_track_short(uint8_t track_id);
const char *mna_preset_name(uint8_t track_id, uint8_t preset_id);
const char *mna_param_label(uint8_t track_id, uint8_t param_idx);
void        mna_preset_defaults(uint8_t track_id, uint8_t preset_id, uint8_t out_p[4]);

#ifdef __cplusplus
}
#endif

#endif /* MNA_VOICES_H */
