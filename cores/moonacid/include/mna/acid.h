#ifndef MNA_ACID_H
#define MNA_ACID_H

#include <stdbool.h>
#include <stdint.h>
#include "mna_osc.h"
#include "mna_filter.h"
#include "mna_env.h"
#include "mna_sat.h"
#include "mna_smooth.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MNA_ACID_WAVE_SAW = 0,
    MNA_ACID_WAVE_SQUARE = 1
} mna_acid_wave_t;

typedef struct {
    mna_acid_wave_t waveform;
    float           tuning_semi;     /* -12 .. +12 */
    float           cutoff_hz;       /* 40 .. 12000 */
    float           resonance;       /* 0.0 .. 1.0 */
    float           env_mod;         /* 0.0 .. 1.0 */
    float           decay_ms;        /* 80 .. 1200 (or up to 3000 in extended mode) */
    float           accent_amt;      /* 0.0 .. 1.0 */
    float           overdrive;       /* 0.0 .. 1.0 */
    bool            filter_18db;     /* true = 18 dB/oct, false = 24 dB/oct */

    /* Extended acid modulation options */
    bool            extended_mode;
    float           accent_decay_ms; /* 50 .. 800 */
    float           filter_tracking; /* 0.0 .. 1.0 */
    float           soft_attack_ms;  /* 1.0 .. 40.0 */
} mna_acid_params_t;

typedef struct {
    uint8_t control_div;
    float              sample_rate;
    mna_acid_params_t  params;

    mna_osc_t          osc;
    mna_diode_ladder_t filter;
    mna_env_t          meg_env;      /* filter envelope */
    mna_env_t          vca_env;      /* amplitude envelope */
    mna_os2x_t         os2x;         /* 2x oversampled overdrive */
    mna_onepole_t      pre_hp;       /* ~42 Hz pre-filter AC coupling tilt */
    mna_onepole_t      dc_block;     /* ~20 Hz HP DC blocker */

    /* Slide & note state */
    float              curr_midi;
    float              target_midi;
    float              slide_coeff;  /* ~60 ms RC glide */
    bool               sliding;
    bool               gate_active;

    /* Accent sweep capacitor circuit (accumulates across consecutive accents) */
    float              accent_sweep_cap;
    float              accent_sweep_decay;
    float              accent_wow;        /* ~10 ms RC bloom follower ("wow" squelch) */
    float              accent_wow_coeff;
    float              accent_vca_boost;

    /* Parameter smoothers */
    mna_smooth_t       sm_cutoff;
    mna_smooth_t       sm_reso;
    mna_smooth_t       sm_env_mod;
    mna_smooth_t       sm_drive;
} mna_acid_voice_t;

void  mna_acid_init(mna_acid_voice_t *v, float sample_rate);
void  mna_acid_set_params(mna_acid_voice_t *v, const mna_acid_params_t *p);
void  mna_acid_note_on(mna_acid_voice_t *v, uint8_t midi_note, bool accent, bool slide);
void  mna_acid_note_off(mna_acid_voice_t *v);
float mna_acid_tick(mna_acid_voice_t *v);

#ifdef __cplusplus
}
#endif

#endif /* MNA_ACID_H */
