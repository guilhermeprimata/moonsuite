#ifndef MHP_VOICES_H
#define MHP_VOICES_H

#include "mhp/dsp.h"
#include "mhp/types.h"

/* ---------------- Track 1: Parametric 6-Piece Hip-Hop Drum Kit ---------------- */
typedef struct {
    /* Kick (bridged-T / acoustic punch hybrid) */
    uint8_t kick_active;
    float   kick_phase;
    float   kick_amp;
    float   kick_amp_mul;
    float   kick_pitch_env;
    float   kick_pitch_mul;
    float   kick_click_env;
    float   kick_base_hz;
    float   kick_vel;

    /* Snare (dual-mode body + Sallen-Key HPF noise + brush option) */
    uint8_t snare_active;
    float   snare_p1, snare_p2;
    float   snare_body_env, snare_body_mul;
    float   snare_noise_env, snare_noise_mul;
    float   snare_vel;
    mhp_svf_t snare_filt;

    /* Clap (4-burst 1kHz BPF comparator + room tail) */
    uint8_t clap_active;
    uint32_t clap_age;
    float   clap_tail_env, clap_tail_mul;
    float   clap_vel;
    mhp_svf_t clap_filt;

    /* Closed & Open Hi-Hats (6 inharmonic Schmitt-trigger oscs + choke) */
    uint8_t ch_active;
    uint8_t oh_active;
    float   hat_ph[6];
    float   ch_env, ch_mul, ch_vel;
    float   oh_env, oh_mul, oh_vel;
    float   oh_choke_mul;
    mhp_svf_t hat_bp;
    mhp_onepole_t hat_hp;

    /* Rimshot / Cowbell / Shaker Perc */
    uint8_t rim_active;
    float   rim_p1, rim_p2;
    float   rim_env, rim_mul, rim_vel;
    mhp_svf_t rim_filt;

    /* Shared kit DSP state (12-bit SP-style decimator + grit + noise) */
    uint32_t rng;
    float    hold_l;
    uint8_t  hold_cnt;
    mhp_onepole_t grit_lp;
    float    kick_env_out; /* Exposed for Kick -> Bass soft sidechain! */
    float    sr;
} mhp_drums_t;

void mhp_drums_init(mhp_drums_t *d, float sr);
void mhp_drums_trigger(mhp_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mhp_track_cfg_t *cfg);
void mhp_drums_process(mhp_drums_t *d, const mhp_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 2: Mono/Legato Hip-Hop Bass (20..250 Hz) ---------------- */
typedef struct {
    uint8_t       active;
    uint8_t       gate;
    uint8_t       cur_note;
    float         cur_hz;
    float         target_hz;
    float         glide_coeff;
    float         ph1, ph2, ph_sub, lfo_ph;
    float         pitch_env;
    float         pitch_mul;
    float         fm_ph, fm_env, fm_mul, fb_prev; /* DX7 Solid/Lately Bass FM op */
    float         vel;
    mhp_adsr_t    amp_env;
    mhp_adsr_t    flt_env;
    mhp_svf_t     flt;
    mhp_onepole_t sub_dc;
    mhp_onepole_t sat_hp; /* Post-distortion 100 Hz HPF for small-speaker translation! */
    float         sr;
} mhp_bass_t;

void mhp_bass_init(mhp_bass_t *b, float sr);
void mhp_bass_note_on(mhp_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mhp_track_cfg_t *cfg);
void mhp_bass_note_off(mhp_bass_t *b);
void mhp_bass_process(mhp_bass_t *b, const mhp_track_cfg_t *cfg, float *out_mono, uint32_t frames);

/* ---------------- Track 3: 3-Voice Harmonic Mid Synth (250..2500 Hz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      hz;
    float      vel;
    float      ph1, ph2, ph3, mod_ph;
    float      tine_env;
    float      fb_prev; /* DX7 operator self-feedback */
    mhp_adsr_t amp_env;
    mhp_adsr_t flt_env;
    mhp_svf_t  flt;
} mhp_mid_voice_t;

typedef struct {
    mhp_mid_voice_t v[MHP_MID_POLY];
    uint32_t        age_ctr;
    float           lfo_ph;
    mhp_onepole_t   hpf_l, hpf_r; /* Auto HPF >= 140 Hz (LIL spectral clean) */
    float           sr;
} mhp_mid_t;

void mhp_mid_init(mhp_mid_t *m, float sr);
void mhp_mid_note_on(mhp_mid_t *m, uint8_t root_note, uint8_t vel, mhp_chord_voicing_t voicing, const mhp_track_cfg_t *cfg);
void mhp_mid_all_notes_off(mhp_mid_t *m);
void mhp_mid_process(mhp_mid_t *m, const mhp_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 4: 2-Voice High Lead / Pad / Bell (2..14 kHz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      cur_hz;
    float      target_hz;
    float      vel;
    float      ph1, ph2, mod_ph;
    float      hi_fb_prev, hi_tine_env, op3_ph; /* DX7 2-pair FM & self-feedback */
    mhp_adsr_t amp_env;
    mhp_adsr_t flt_env;
    mhp_svf_t  flt;
} mhp_hi_voice_t;

typedef struct {
    mhp_hi_voice_t v[MHP_HI_POLY];
    uint32_t       age_ctr;
    uint32_t       rng;
    float          vib_ph;
    mhp_onepole_t  hpf_l, hpf_r; /* Auto HPF >= 260 Hz (keeps Bass/Mid clean) */
    float          sr;
} mhp_hi_t;

void mhp_hi_init(mhp_hi_t *h, float sr);
void mhp_hi_note_on(mhp_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mhp_track_cfg_t *cfg);
void mhp_hi_all_notes_off(mhp_hi_t *h);
void mhp_hi_process(mhp_hi_t *h, const mhp_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* Preset name helpers (100% original trademark-free labels) */
const char *mhp_track_name(uint8_t track_id);
const char *mhp_track_short(uint8_t track_id);
const char *mhp_preset_name(uint8_t track_id, uint8_t preset_idx);
const char *mhp_param_label(uint8_t track_id, uint8_t param_idx);
void        mhp_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4]);

#endif /* MHP_VOICES_H */
