#include "mna_osc.h"
#include "mna_dsp_math.h"
#include <math.h>

void mna_osc_init(mna_osc_t *o)
{
    if (!o) return;
    o->phase = 0.0f;
    o->phase_inc = 0.002f;
    o->inv_phase_inc = 500.0f;
    o->tri_state = 0.0f;
}

void mna_osc_set_freq(mna_osc_t *o, float freq_hz, float sample_rate)
{
    if (!o || sample_rate <= 0.0f) return;
    float f = mna_clampf(freq_hz, 0.1f, sample_rate * 0.45f);
    o->phase_inc = f / sample_rate;
    o->inv_phase_inc = (o->phase_inc > 1e-6f) ? (1.0f / o->phase_inc) : 0.0f;
}

float mna_poly_blep_fast(float t, float dt, float inv_dt)
{
    if (dt <= 0.0f) return 0.0f;
    if (t < dt) {
        float u = t * inv_dt;
        return u + u - u * u - 1.0f;
    } else if (t > 1.0f - dt) {
        float u = (t - 1.0f) * inv_dt;
        return u * u + u + u + 1.0f;
    }
    return 0.0f;
}

float mna_poly_blep(float t, float dt)
{
    if (dt <= 0.0f) return 0.0f;
    return mna_poly_blep_fast(t, dt, 1.0f / dt);
}

float mna_osc_tick(mna_osc_t *o, mna_wave_t wave)
{
    float p = o->phase;
    float dt = o->phase_inc;
    float inv_dt = o->inv_phase_inc;
    float out = 0.0f;

    switch (wave) {
    case MNA_WAVE_SAW: {
        out = (2.0f * p - 1.0f) - mna_poly_blep_fast(p, dt, inv_dt);
        break;
    }
    case MNA_WAVE_SQUARE: {
        out = (p < 0.5f) ? 1.0f : -1.0f;
        out += mna_poly_blep_fast(p, dt, inv_dt);
        float p2 = p + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        out -= mna_poly_blep_fast(p2, dt, inv_dt);
        break;
    }
    case MNA_WAVE_SINE: {
        out = mna_fast_sin_phase(p);
        break;
    }
    case MNA_WAVE_TRI: {
        float sq = (p < 0.5f) ? 1.0f : -1.0f;
        sq += mna_poly_blep_fast(p, dt, inv_dt);
        float p2 = p + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        sq -= mna_poly_blep_fast(p2, dt, inv_dt);
        /* Leaky integration of PolyBLEP square -> bandlimited triangle */
        o->tri_state = mna_flush_denormal(dt * sq * 4.0f + (1.0f - dt * 0.1f) * o->tri_state);
        out = mna_clampf(o->tri_state, -1.2f, 1.2f);
        break;
    }
    }

    p += dt;
    if (p >= 1.0f) p -= 1.0f;
    o->phase = p;
    return out;
}

float mna_osc_tick_naive_saw(mna_osc_t *o)
{
    float out = 2.0f * o->phase - 1.0f;
    o->phase += o->phase_inc;
    if (o->phase >= 1.0f) o->phase -= 1.0f;
    return out;
}
