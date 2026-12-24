#ifndef MNA_SAT_H
#define MNA_SAT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef float (*mna_nl_fn_t)(float x, float drive, void *ctx);

/* Half-band 2x oversampling state (lightweight 2-stage allpass IIR) */
typedef struct {
    float up_z1;
    float dn_a[2];
    float dn_b[2];
    float prev_in;
} mna_os2x_t;

void  mna_os2x_init(mna_os2x_t *os);
float mna_sat_soft(float x, float drive);
float mna_sat_asym_diode(float x, float drive);
float mna_os2x_process(mna_os2x_t *os, float in, mna_nl_fn_t fn, float drive, void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* MNA_SAT_H */
