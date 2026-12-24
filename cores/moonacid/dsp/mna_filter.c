#include "mna_filter.h"
#include "mna_dsp_math.h"
#include <math.h>

void mna_svf_init(mna_svf_t *f)
{
    if (!f) return;
    f->ic1eq = 0.0f;
    f->ic2eq = 0.0f;
    f->g = 0.1f;
    f->k = 1.0f;
    f->a1 = 1.0f;
    f->a2 = 0.0f;
    f->a3 = 0.0f;
}

void mna_svf_set(mna_svf_t *f, float cutoff_hz, float q, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    float fc = mna_clampf(cutoff_hz, 10.0f, sample_rate * 0.45f);
    float q_clamped = mna_clampf(q, 0.5f, 20.0f);
    f->g = mna_fast_tanf(MNA_PI * fc / sample_rate);
    f->k = 1.0f / q_clamped;
    f->a1 = 1.0f / (1.0f + f->g * (f->g + f->k));
    f->a2 = f->g * f->a1;
    f->a3 = f->g * f->a2;
}

void mna_svf_set_res(mna_svf_t *f, float cutoff_hz, float res_0_1, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    float fc = mna_clampf(cutoff_hz, 20.0f, sample_rate * 0.42f);
    float r = mna_clampf(res_0_1, 0.0f, 0.94f);
    float g = mna_fast_tanf(MNA_PI * fc / sample_rate);
    float k = 2.0f - 1.92f * r;
    float a1 = 1.0f / (1.0f + g * (g + k));
    f->g = g;
    f->k = k;
    f->a1 = a1;
    f->a2 = g * a1;
    f->a3 = g * f->a2;
}

void mna_svf_tick(mna_svf_t *f, float in, float *out_lp, float *out_bp, float *out_hp)
{
    float v3 = in - f->ic2eq;
    float v1 = f->a1 * f->ic1eq + f->a2 * v3;
    float v2 = f->ic2eq + f->a2 * f->ic1eq + f->a3 * v3;
    f->ic1eq = mna_flush_denormal(2.0f * v1 - f->ic1eq);
    f->ic2eq = mna_flush_denormal(2.0f * v2 - f->ic2eq);

    if (out_lp) *out_lp = v2;
    if (out_bp) *out_bp = v1;
    if (out_hp) *out_hp = in - f->k * v1 - v2;
}

void mna_onepole_init(mna_onepole_t *f)
{
    if (!f) return;
    f->z1 = 0.0f;
    f->g = 0.1f;
}

void mna_onepole_set(mna_onepole_t *f, float cutoff_hz, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    float fc = mna_clampf(cutoff_hz, 5.0f, sample_rate * 0.45f);
    float wd = mna_fast_tanf(MNA_PI * fc / sample_rate);
    f->g = wd / (1.0f + wd);
}

float mna_onepole_lp(mna_onepole_t *f, float in)
{
    float v = (in - f->z1) * f->g;
    float y = v + f->z1;
    f->z1 = mna_flush_denormal(y + v);
    return y;
}

float mna_onepole_hp(mna_onepole_t *f, float in)
{
    return in - mna_onepole_lp(f, in);
}

void mna_diode_init(mna_diode_ladder_t *f)
{
    if (!f) return;
    for (int i = 0; i < 4; ++i) f->s[i] = 0.0f;
    f->hp_s = 0.0f;
    f->drive = 1.0f;
    f->mode_18db = 1; /* classic 18 dB/oct half-cap acid default */
    mna_diode_set(f, 400.0f, 0.5f, 44118.0f);
}

void mna_diode_set(mna_diode_ladder_t *f, float cutoff_hz, float reso_0_1, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    /* Scale corner so the coupled diode resonant peak lands right on cutoff_hz */
    float scale = f->mode_18db ? 0.78f : 0.94f;
    float fc = mna_clampf(cutoff_hz * scale, 15.0f, sample_rate * 0.43f);
    float r = mna_clampf(reso_0_1, 0.0f, 1.0f);

    float wd = mna_fast_tanf(MNA_PI * fc / sample_rate);
    /* Classic 18 dB/oct acid topology: stage 1 capacitor is half-size (2x corner freq) */
    float g0 = f->mode_18db ? (wd * 2.0f) : wd;
    float g  = wd;
    const float b = 0.5f;

    float d3 = 1.0f + g;
    float inv_d3 = 1.0f / d3;
    float G3 = g * inv_d3;

    float d2 = 1.0f + g * (1.0f + b - b * G3);
    float inv_d2 = 1.0f / d2;
    float G2 = g * inv_d2;

    float d1 = 1.0f + g * (1.0f + b - b * G2);
    float inv_d1 = 1.0f / d1;
    float G1 = g * inv_d1;

    float d0 = 1.0f + g0 * (1.0f + b - b * G1);
    float inv_d0 = 1.0f / d0;
    float G0 = g0 * inv_d0;

    /* 180 Hz 1-pole TPT high-pass inside feedback loop preserves sub-bass at high resonance */
    float g_hp = mna_fast_tanf(MNA_PI * 180.0f / sample_rate);
    float inv_dhp = 1.0f / (1.0f + g_hp);
    float a_hp = g_hp * inv_dhp;

    /* Musical resonance curve: strong liquid squelch from 40%..100% without collapsing */
    float r_curve = (r > 0.0f) ? (r * (0.45f + 0.55f * sqrtf(r))) : 0.0f;
    float k = r_curve * (f->mode_18db ? 13.5f : 11.7f);

    f->g0 = g0;
    f->g = g;
    f->G0 = G0; f->G1 = G1; f->G2 = G2; f->G3 = G3;
    f->inv_d0 = inv_d0; f->inv_d1 = inv_d1; f->inv_d2 = inv_d2; f->inv_d3 = inv_d3;
    f->G_tot = G0 * G1 * G2 * G3;
    f->a_hp = a_hp;
    f->inv_dhp = inv_dhp;
    f->hp_gain = 1.0f - a_hp;
    f->k = k;
    f->inv_u_denom = 1.0f / (1.0f + k * f->hp_gain * f->G_tot);
    f->in_gain = 1.0f + 0.16f * k;
}

float mna_diode_tick(mna_diode_ladder_t *f, float in)
{
    const float bg  = 0.5f * f->g;
    const float bg0 = 0.5f * f->g0;

    /* Backward substitution for 4 coupled diode-ladder stages (zero divisions!) */
    float S3 = f->s[3] * f->inv_d3;
    float S2 = (f->s[2] + bg  * S3) * f->inv_d2;
    float S1 = (f->s[1] + bg  * S2) * f->inv_d1;
    float S0 = (f->s[0] + bg0 * S1) * f->inv_d0;
    float S_tot = f->G3 * (f->G2 * (f->G1 * S0 + S1) + S2) + S3;

    /* High-passed zero-delay feedback (sub-bass stays fat at max resonance) */
    float S_fb = f->hp_gain * S_tot - f->hp_s * f->inv_dhp;
    float x = in * f->drive * f->in_gain;
    float u = (x - f->k * S_fb) * f->inv_u_denom;

    /* Soft division-free diode nonlinearity at ladder input (warm singing squelch, bounded) */
    float u_sat = mna_soft_clip(u * 0.45f) * 2.2222222f;

    /* Forward propagation + TPT trapezoidal state updates */
    float y0 = f->G0 * u_sat + S0;
    float y1 = f->G1 * y0    + S1;
    float y2 = f->G2 * y1    + S2;
    float y3 = f->G3 * y2    + S3;

    f->s[0] = mna_flush_denormal(2.0f * y0 - f->s[0]);
    f->s[1] = mna_flush_denormal(2.0f * y1 - f->s[1]);
    f->s[2] = mna_flush_denormal(2.0f * y2 - f->s[2]);
    f->s[3] = mna_flush_denormal(2.0f * y3 - f->s[3]);

    float y_lp = f->a_hp * y3 + f->hp_s * f->inv_dhp;
    f->hp_s = mna_flush_denormal(2.0f * y_lp - f->hp_s);

    return y3;
}
