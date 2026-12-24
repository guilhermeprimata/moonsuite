#ifndef MNA_SMOOTH_H
#define MNA_SMOOTH_H

#include "mna_dsp_math.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float current;
    float target;
    float coeff;
} mna_smooth_t;

void mna_smooth_init(mna_smooth_t *s, float initial, float time_ms, float sample_rate);
void mna_smooth_set_time(mna_smooth_t *s, float time_ms, float sample_rate);

static inline void mna_smooth_set_target(mna_smooth_t *s, float target)
{
    s->target = target;
}

static inline float mna_smooth_tick(mna_smooth_t *s)
{
    s->current = mna_flush_denormal(s->current + (s->target - s->current) * s->coeff);
    return s->current;
}

#ifdef __cplusplus
}
#endif

#endif /* MNA_SMOOTH_H */
