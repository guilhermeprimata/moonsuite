#ifndef MNA_FX_H
#define MNA_FX_H

#include "mna_dsp_math.h"
#include "mna_filter.h"
#include "mna/types.h"
#include "mna/chop.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compact static delay & 2:1 decimated FDN reverb buffers (SRAM-friendly for FM-1!) */
#define MNA_DELAY_MAX_SAMPLES 16384u /* 2:1 decimated -> ~742 ms @ 44.1 kHz */
#define MNA_REV_D0 443u
#define MNA_REV_D1 563u
#define MNA_REV_D2 683u
#define MNA_REV_D3 797u

typedef struct {
    /* Smooth track gains (anti-click mute/solo) */
    float trk_gain[MNA_NUM_TRACKS];
    float peak[MNA_NUM_TRACKS];
    float master_peak;
    float master_gain; /* Web/host trim (default 1.0f) */
    float sc_env;      /* Kick -> Acid sidechain ducking envelope */

    /* FX 0: Global Filter */
    mna_svf_t flt_l, flt_r;
    float     flt_mix_sm;

    /* FX 1: Global Saturation / Acid Drive */
    mna_onepole_t sat_lp_l, sat_lp_r;
    float         sat_hold_l, sat_hold_r;
    uint8_t       sat_hold_cnt;
    float         sat_mix_sm;

    /* FX 2: Global Synced Stereo Delay (2:1 decimated) */
    int16_t       dly_buf_l[MNA_DELAY_MAX_SAMPLES];
    int16_t       dly_buf_r[MNA_DELAY_MAX_SAMPLES];
    uint32_t      dly_w;
    uint8_t       dly_decim;
    float         dly_last_l, dly_last_r;
    mna_onepole_t dly_lp_l, dly_lp_r;
    mna_onepole_t dly_hp_l, dly_hp_r;
    float         dly_mix_sm;

    /* FX 3: Global 2:1 Decimated 4x4 Hadamard FDN Reverb */
    float         rev_b0[MNA_REV_D0];
    float         rev_b1[MNA_REV_D1];
    float         rev_b2[MNA_REV_D2];
    float         rev_b3[MNA_REV_D3];
    uint16_t      rev_i0, rev_i1, rev_i2, rev_i3;
    float         rev_lp[4];
    uint8_t       rev_decim;
    float         rev_last_l, rev_last_r;
    float         rev_mix_sm;

    /* Master Bus Glue & Limiter */
    float         comp_env;
    float         scope[64];
    uint8_t       scope_w;
    float         sr;

    /* 27-Key Live CHOP Remix Engine + static scratch buses */
    mna_chop_t    chop;
    float         chop_bus_l[256];
    float         chop_bus_r[256];
    float         dry_bus_l[256];
    float         dry_bus_r[256];
} mna_mixer_fx_t;

void mna_mixer_fx_init(mna_mixer_fx_t *m, float sr);
void mna_mixer_fx_process(mna_mixer_fx_t *m,
                          const mna_project_t *proj,
                          const float *in_l[MNA_NUM_TRACKS],
                          const float *in_r[MNA_NUM_TRACKS],
                          float kick_env,
                          float *out_lr,
                          uint32_t frames);

#ifdef __cplusplus
}
#endif

#endif /* MNA_FX_H */
