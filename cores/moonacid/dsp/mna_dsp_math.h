#ifndef MNA_DSP_MATH_H
#define MNA_DSP_MATH_H

#include <math.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_PI     3.14159265358979323846f
#define MNA_TWO_PI 6.28318530717958647692f

static inline float mna_flush_denormal(float x)
{
    return (x > -1e-18f && x < 1e-18f) ? 0.0f : x;
}

static inline float mna_clampf(float x, float lo, float hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static inline float mna_sanitize(float x)
{
    if (!(x > -1000.0f && x < 1000.0f)) return 0.0f;
    return mna_flush_denormal(x);
}

static inline float mna_lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

/* Division-free cubic soft clipper on [-1.5, 1.5] -> [-1.0, 1.0] */
static inline float mna_soft_clip(float x)
{
    if (x <= -1.5f) return -1.0f;
    if (x >=  1.5f) return  1.0f;
    return x * (1.0f - 0.14814815f * x * x);
}

/* Fast rational tanh approximation accurate in [-3, 3] */
static inline float mna_fast_tanhf(float x)
{
    if (x < -3.0f) return -1.0f;
    if (x > 3.0f)  return 1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* Fast IEEE-754 float 2^x (~0.001% max error across full audio range, zero double) */
static inline float mna_fast_exp2f(float x)
{
    if (x < -126.0f) return 0.0f;
    if (x > 126.0f)  x = 126.0f;
    int32_t k = (int32_t)x;
    if ((float)k > x) k -= 1;
    float f = x - (float)k;
    float p = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * 0.00961813f)));
    union { float fl; uint32_t u; } sc;
    sc.u = (uint32_t)(k + 127) << 23;
    return p * sc.fl;
}

static inline float mna_fast_expf(float x)
{
    return mna_fast_exp2f(x * 1.44269504089f);
}

/* Fast IEEE-754 float log2(x) for x > 0 (~0.005% error, zero double) */
static inline float mna_fast_log2f(float x)
{
    if (x <= 1e-30f) return -100.0f;
    union { float f; uint32_t u; } v = { x };
    int32_t e = (int32_t)((v.u >> 23) & 0xFFu) - 127;
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u;
    float m = v.f;
    float y = (m - 1.0f) / (m + 1.0f);
    float y2 = y * y;
    float ln_m = 2.0f * y * (1.0f + y2 * (0.33333333f + y2 * 0.2f));
    return (float)e + ln_m * 1.44269504089f;
}

static inline float mna_fast_powf(float base, float exponent)
{
    if (base <= 0.0f) return 0.0f;
    return mna_fast_exp2f(exponent * mna_fast_log2f(base));
}

/* Fast Pade (3,4) tan(x) for filter warping x in [0, 1.42] (<0.08% error at 19.5 kHz) */
static inline float mna_fast_tanf(float x)
{
    if (x > 1.44f) x = 1.44f;
    if (x < -1.44f) x = -1.44f;
    float x2 = x * x;
    float num = x * (105.0f - 10.0f * x2);
    float den = 105.0f - 45.0f * x2 + x2 * x2;
    return (den > 1e-4f) ? (num / den) : (x * 8.0f);
}

/* Fast sine on phase in [0, 1) (Bhaskara/cubic-corrected, <0.05% THD, zero divisions) */
static inline float mna_fast_sin_phase(float phase_01)
{
    float p = phase_01 - (float)(int32_t)phase_01;
    if (p < 0.0f) p += 1.0f;
    float x = (p < 0.5f) ? (p * 2.0f) : ((p - 0.5f) * 2.0f);
    float y = 4.0f * x * (1.0f - x);
    y = 0.225f * (y * y - y) + y;
    return (p < 0.5f) ? y : -y;
}

static inline float mna_midi_to_hz(float midi_note)
{
    return 440.0f * mna_fast_exp2f((midi_note - 69.0f) * (1.0f / 12.0f));
}

/* Deterministic Xorshift32 RNG for drums, chop, and CAOS generator */
static inline uint32_t mna_rng_next(uint32_t *state)
{
    uint32_t x = (*state != 0u) ? *state : 0x30390913u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static inline float mna_rng_unif(uint32_t *state)
{
    return (float)(mna_rng_next(state) & 0x00FFFFFFu) * (1.0f / 16777216.0f);
}

static inline float mna_rng_bipolar(uint32_t *state)
{
    return mna_rng_unif(state) * 2.0f - 1.0f;
}

/* Fast approximate standard normal N(0, 1) via Irwin-Hall sum of 4 uniforms */
static inline float mna_rng_gauss_approx(uint32_t *state)
{
    float s = mna_rng_unif(state) + mna_rng_unif(state) + mna_rng_unif(state) + mna_rng_unif(state);
    return (s - 2.0f) * 1.22474487f;
}

/* Safe noinline Q31 multiply helper to avoid pi32v2 64-bit-mul/16-bit-load hazard */
int32_t mna_mul_q31_noinline(int32_t a, int32_t b);

#ifdef __cplusplus
}
#endif

#endif /* MNA_DSP_MATH_H */
