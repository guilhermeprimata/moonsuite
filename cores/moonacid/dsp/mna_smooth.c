#include "mna_smooth.h"
#include <math.h>

void mna_smooth_init(mna_smooth_t *s, float initial, float time_ms, float sample_rate)
{
    if (!s) return;
    s->current = initial;
    s->target = initial;
    mna_smooth_set_time(s, time_ms, sample_rate);
}

void mna_smooth_set_time(mna_smooth_t *s, float time_ms, float sample_rate)
{
    if (!s) return;
    if (time_ms <= 0.05f || sample_rate <= 0.0f) {
        s->coeff = 1.0f;
        return;
    }
    float samples = (time_ms * 0.001f) * sample_rate;
    s->coeff = 1.0f - expf(-1.0f / samples);
}
