#ifndef MNA_OSC_H
#define MNA_OSC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MNA_WAVE_SAW = 0,
    MNA_WAVE_SQUARE,
    MNA_WAVE_SINE,
    MNA_WAVE_TRI
} mna_wave_t;

typedef struct {
    float phase;         /* 0.0 .. 1.0 */
    float phase_inc;     /* freq / sample_rate */
    float inv_phase_inc; /* precomputed 1 / phase_inc (zero per-sample divisions!) */
    float tri_state;     /* leaky integrator for PolyBLEP triangle */
} mna_osc_t;

void  mna_osc_init(mna_osc_t *o);
void  mna_osc_set_freq(mna_osc_t *o, float freq_hz, float sample_rate);
float mna_poly_blep(float t, float dt);
float mna_poly_blep_fast(float t, float dt, float inv_dt);
float mna_osc_tick(mna_osc_t *o, mna_wave_t wave);
float mna_osc_tick_naive_saw(mna_osc_t *o);

#ifdef __cplusplus
}
#endif

#endif /* MNA_OSC_H */
