#ifndef MLF_FX_H
#define MLF_FX_H

#include "mlf/dsp.h"
#include "mlf/types.h"
#include "mlf/chop.h"

/* Compact static delay & 2:1 decimated FDN reverb buffers (SRAM-friendly for FM-1) */
#define MLF_DELAY_MAX_SAMPLES 16384u /* 2:1 decimated -> ~742 ms @ 44.118 kHz */
#define MLF_REV_D0 443u
#define MLF_REV_D1 563u
#define MLF_REV_D2 683u
#define MLF_REV_D3 797u

typedef struct {
    /* Smooth track gains (anti-click mute/solo) */
    float trk_gain[MLF_NUM_TRACKS];
    float peak[MLF_NUM_TRACKS];
    float master_peak;
    float master_gain; /* Optional host/web scalar (1.0 default) */
    float sc_env;      /* Kick -> Bass warm breathing sidechain */

    /* FX 0: Global Filter (bipolar Underwater LP / DJ HP) */
    mlf_svf_t flt_l, flt_r;
    float     flt_mix_sm;

    /* FX 1: Global Tape / 12-bit / Vinyl Saturation */
    mlf_onepole_t sat_lp_l, sat_lp_r;
    float         sat_hold_l, sat_hold_r;
    uint8_t       sat_hold_cnt;
    uint32_t      vinyl_rng;
    float         sat_mix_sm;

    /* FX 2: Global Synced Stereo Tape Delay (2:1 decimated) */
    int16_t       dly_buf_l[MLF_DELAY_MAX_SAMPLES];
    int16_t       dly_buf_r[MLF_DELAY_MAX_SAMPLES];
    uint32_t      dly_w;
    uint8_t       dly_decim;
    float         dly_last_l, dly_last_r;
    mlf_onepole_t dly_lp_l, dly_lp_r;
    mlf_onepole_t dly_hp_l, dly_hp_r;
    float         dly_mix_sm;

    /* FX 3: Global 2:1 Decimated 4x4 Hadamard Warm Reverb */
    float         rev_b0[MLF_REV_D0];
    float         rev_b1[MLF_REV_D1];
    float         rev_b2[MLF_REV_D2];
    float         rev_b3[MLF_REV_D3];
    uint16_t      rev_i0, rev_i1, rev_i2, rev_i3;
    float         rev_lp[4];
    uint8_t       rev_decim;
    float         rev_last_l, rev_last_r;
    float         rev_mix_sm;

    /* Master Bus Tape Glue & Brickwall Limiter */
    float         comp_env;
    float         scope[64];
    uint8_t       scope_w;
    float         sr;

    /* 27-Key Live CHOP Remix Engine + static scratch buses */
    mlf_chop_t    chop;
    float         chop_bus_l[256];
    float         chop_bus_r[256];
    float         dry_bus_l[256];
    float         dry_bus_r[256];
} mlf_mixer_fx_t;

void mlf_mixer_fx_init(mlf_mixer_fx_t *m, float sr);
void mlf_mixer_fx_process(mlf_mixer_fx_t *m,
                          const mlf_project_t *proj,
                          const float *in_l[MLF_NUM_TRACKS],
                          const float *in_r[MLF_NUM_TRACKS],
                          float kick_env,
                          float *out_lr,
                          uint32_t frames);

#endif /* MLF_FX_H */
