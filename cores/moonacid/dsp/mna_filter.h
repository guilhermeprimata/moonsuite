#ifndef MNA_FILTER_H
#define MNA_FILTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* ZDF / TPT State Variable Filter */
typedef struct {
    float ic1eq;
    float ic2eq;
    float g;
    float k;
    float a1, a2, a3;
} mna_svf_t;

void  mna_svf_init(mna_svf_t *f);
void  mna_svf_set(mna_svf_t *f, float cutoff_hz, float q, float sample_rate);
void  mna_svf_set_res(mna_svf_t *f, float cutoff_hz, float res_0_1, float sample_rate);
void  mna_svf_tick(mna_svf_t *f, float in, float *out_lp, float *out_bp, float *out_hp);

/* One-pole TPT filter */
typedef struct {
    float z1;
    float g;
} mna_onepole_t;

void  mna_onepole_init(mna_onepole_t *f);
void  mna_onepole_set(mna_onepole_t *f, float cutoff_hz, float sample_rate);
float mna_onepole_lp(mna_onepole_t *f, float in);
float mna_onepole_hp(mna_onepole_t *f, float in);

/* 4-pole coupled ZDF Diode-Ladder Filter (18 dB half-cap / 24 dB symmetric + feedback HPF)
 * Zero per-sample float divisions in mna_diode_tick(). */
typedef struct {
    float s[4];
    float hp_s;
    float g0;
    float g;
    float G0, G1, G2, G3;
    float inv_d0, inv_d1, inv_d2, inv_d3;
    float G_tot;
    float a_hp, inv_dhp, hp_gain;
    float k;
    float inv_u_denom; /* precomputed 1 / (1 + k * hp_gain * G_tot) */
    float in_gain;
    float drive;
    int   mode_18db;   /* 0 = 24 dB/oct, 1 = 18 dB/oct asymmetric (half-cap stage 1) */
} mna_diode_ladder_t;

void  mna_diode_init(mna_diode_ladder_t *f);
void  mna_diode_set(mna_diode_ladder_t *f, float cutoff_hz, float reso_0_1, float sample_rate);
float mna_diode_tick(mna_diode_ladder_t *f, float in);

#ifdef __cplusplus
}
#endif

#endif /* MNA_FILTER_H */
