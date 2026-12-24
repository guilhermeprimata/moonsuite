#ifndef MLF_VOICES_H
#define MLF_VOICES_H

#include "mlf/dsp.h"
#include "mlf/types.h"

/* ---------------- Track 1: Parametric 6-Piece Dusty Lo-Fi Drum Kit ---------------- */
typedef struct {
    /* Kick (warm thumpy lo-fi / tape 808 hybrid) */
    uint8_t kick_active;
    float   kick_phase;
    float   kick_amp;
    float   kick_amp_mul;
    float   kick_pitch_env;
    float   kick_pitch_mul;
    float   kick_click_env;
    float   kick_base_hz;
    float   kick_vel;

    /* Snare (warm body + dusty vinyl brush / tape noise) */
    uint8_t snare_active;
    float   snare_p1, snare_p2;
    float   snare_body_env, snare_body_mul;
    float   snare_noise_env, snare_noise_mul;
    float   snare_vel;
    mlf_svf_t snare_filt;

    /* Clap (4-burst dusty room clap) */
    uint8_t  clap_active;
    uint32_t clap_age;
    float    clap_tail_env, clap_tail_mul;
    float    clap_vel;
    mlf_svf_t clap_filt;

    /* Closed & Open Hi-Hats (6 inharmonic oscs + soft brush noise + smooth choke) */
    uint8_t ch_active;
    uint8_t oh_active;
    float   hat_ph[6];
    float   ch_env, ch_mul, ch_vel;
    float   oh_env, oh_mul, oh_vel;
    float   oh_choke_mul;
    mlf_svf_t hat_bp;
    mlf_onepole_t hat_hp;

    /* Rimshot / Cozy Woodblock / Percussion */
    uint8_t rim_active;
    float   rim_p1, rim_p2;
    float   rim_env, rim_mul, rim_vel;
    mlf_svf_t rim_filt;

    /* Shared kit DSP state (12-bit dust decimator + warm LPF + vinyl crackle dust) */
    uint32_t      rng;
    float         hold_l;
    uint8_t       hold_cnt;
    mlf_onepole_t dust_lp;
    float         kick_env_out; /* Exposed for Kick -> Bass warm breathing sidechain */
    float         sr;
} mlf_drums_t;

void mlf_drums_init(mlf_drums_t *d, float sr);
void mlf_drums_trigger(mlf_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mlf_track_cfg_t *cfg);
void mlf_drums_process(mlf_drums_t *d, const mlf_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 2: Warm Round Lo-Fi Bass (Strict Mono <120 Hz) ---------------- */
typedef struct {
    uint8_t       active;
    uint8_t       gate;
    uint8_t       cur_note;
    float         cur_hz;
    float         target_hz;
    float         glide_coeff;
    float         ph1, ph2, lfo_ph;
    float         pluck_env;
    float         pluck_mul;
    float         vel;
    mlf_adsr_t    amp_env;
    mlf_adsr_t    flt_env;
    mlf_svf_t     flt;
    mlf_onepole_t sub_dc;
    mlf_onepole_t warm_hp; /* Parallel >105 Hz harmonic warmth for small speakers */
    float         sr;
} mlf_bass_t;

void mlf_bass_init(mlf_bass_t *b, float sr);
void mlf_bass_note_on(mlf_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mlf_track_cfg_t *cfg);
void mlf_bass_note_off(mlf_bass_t *b);
void mlf_bass_process(mlf_bass_t *b, const mlf_track_cfg_t *cfg, float *out_mono, uint32_t frames);

/* ---------------- Track 3: 3-Voice Cozy Jazz Chords / Keys (HPF >=145 Hz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      hz;
    float      vel;
    float      ph1, ph2, ph3, mod_ph;
    float      tine_env;
    mlf_adsr_t amp_env;
    mlf_adsr_t flt_env;
    mlf_svf_t  flt;
} mlf_chord_voice_t;

typedef struct {
    mlf_chord_voice_t v[MLF_CHORD_POLY];
    uint32_t          age_ctr;
    float             wow_ph;
    float             trem_ph;
    mlf_onepole_t     hpf_l, hpf_r; /* Auto HPF >= 145 Hz */
    float             sr;
} mlf_chord_t;

void mlf_chord_init(mlf_chord_t *m, float sr);
void mlf_chord_note_on(mlf_chord_t *m, uint8_t root_note, uint8_t vel, mlf_chord_voicing_t voicing, const mlf_track_cfg_t *cfg);
void mlf_chord_all_notes_off(mlf_chord_t *m);
void mlf_chord_process(mlf_chord_t *m, const mlf_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 4: 2-Voice Lo-Fi Lead / Texture (HPF >=260 Hz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      cur_hz;
    float      target_hz;
    float      vel;
    float      ph1, ph2, mod_ph;
    mlf_adsr_t amp_env;
    mlf_adsr_t flt_env;
    mlf_svf_t  flt;
} mlf_lead_voice_t;

typedef struct {
    mlf_lead_voice_t v[MLF_LEAD_POLY];
    uint32_t         age_ctr;
    uint32_t         rng;
    float            vib_ph;
    mlf_onepole_t    air_lp;
    mlf_onepole_t    hpf_l, hpf_r; /* Auto HPF >= 260 Hz */
    float            sr;
} mlf_lead_t;

void mlf_lead_init(mlf_lead_t *h, float sr);
void mlf_lead_note_on(mlf_lead_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mlf_track_cfg_t *cfg);
void mlf_lead_all_notes_off(mlf_lead_t *h);
void mlf_lead_process(mlf_lead_t *h, const mlf_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* Preset metadata helpers */
const char *mlf_track_name(uint8_t track_id);
const char *mlf_track_short(uint8_t track_id);
const char *mlf_preset_name(uint8_t track_id, uint8_t preset_idx);
const char *mlf_param_label(uint8_t track_id, uint8_t param_idx);
void        mlf_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4]);

#endif /* MLF_VOICES_H */
