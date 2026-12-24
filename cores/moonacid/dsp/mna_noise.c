#include "mna_noise.h"
#include "mna_dsp_math.h"

void mna_noise_init(mna_noise_t *n, uint32_t seed)
{
    if (!n) return;
    n->state = seed ? seed : 0x12345678u;
    n->b0 = n->b1 = n->b2 = 0.0f;
}

float mna_noise_white(mna_noise_t *n)
{
    uint32_t x = n->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    n->state = x;
    /* Map to [-1.0, 1.0] */
    return ((float)(int32_t)x) * 4.656612873e-10f;
}

float mna_noise_pink(mna_noise_t *n)
{
    float white = mna_noise_white(n);
    n->b0 = mna_flush_denormal(0.99765f * n->b0 + white * 0.0990460f);
    n->b1 = mna_flush_denormal(0.96300f * n->b1 + white * 0.2965164f);
    n->b2 = mna_flush_denormal(0.57000f * n->b2 + white * 1.0526913f);
    return (n->b0 + n->b1 + n->b2 + white * 0.1848f) * 0.22f;
}
