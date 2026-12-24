#ifndef MNA_ENV_H
#define MNA_ENV_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MNA_ENV_IDLE = 0,
    MNA_ENV_ATTACK,
    MNA_ENV_DECAY
} mna_env_stage_t;

typedef struct {
    mna_env_stage_t stage;
    float           value;
    float           attack_coeff;
    float           decay_coeff;
    float           level;
} mna_env_t;

void  mna_env_init(mna_env_t *e);
void  mna_env_set_times(mna_env_t *e, float attack_ms, float decay_ms, float sample_rate);
void  mna_env_trigger(mna_env_t *e, float level);
void  mna_env_retrigger(mna_env_t *e, float level);
float mna_env_tick(mna_env_t *e);

/* Fast ADSR envelope (zero per-sample divisions) for Rave Hi poly synth */
typedef struct {
    uint8_t stage; /* 0=idle, 1=atk, 2=dec, 3=sus, 4=rel */
    float   val;
    float   atk_inc;
    float   dec_mul;
    float   sus_lvl;
    float   rel_mul;
} mna_adsr_t;

void  mna_adsr_init(mna_adsr_t *e);
void  mna_adsr_set(mna_adsr_t *e, float atk_s, float dec_s, float sus, float rel_s, float sr);
void  mna_adsr_gate(mna_adsr_t *e, bool on);
float mna_adsr_tick(mna_adsr_t *e);

#ifdef __cplusplus
}
#endif

#endif /* MNA_ENV_H */
