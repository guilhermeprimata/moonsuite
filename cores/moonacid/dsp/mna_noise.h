#ifndef MNA_NOISE_H
#define MNA_NOISE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t state;
    float    b0, b1, b2; /* pink noise shaping */
} mna_noise_t;

void  mna_noise_init(mna_noise_t *n, uint32_t seed);
float mna_noise_white(mna_noise_t *n);
float mna_noise_pink(mna_noise_t *n);

#ifdef __cplusplus
}
#endif

#endif /* MNA_NOISE_H */
