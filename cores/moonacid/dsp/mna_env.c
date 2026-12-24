#include "mna_env.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

void mna_env_init(mna_env_t *e)
{
    if (!e) return;
    e->stage = MNA_ENV_IDLE;
    e->value = 0.0f;
    e->attack_coeff = 0.1f;
    e->decay_coeff = 0.999f;
    e->level = 1.0f;
}

void mna_env_set_times(mna_env_t *e, float attack_ms, float decay_ms, float sample_rate)
{
    if (!e || sample_rate <= 0.0f) return;
    if (attack_ms <= 0.05f) {
        e->attack_coeff = 1.0f;
    } else {
        float sa = (attack_ms * 0.001f) * sample_rate;
        e->attack_coeff = 1.0f - expf(-1.0f / sa);
    }

    float sd = (decay_ms > 0.5f ? decay_ms : 0.5f) * 0.001f * sample_rate;
    e->decay_coeff = expf(-1.0f / sd);
}

void mna_env_trigger(mna_env_t *e, float level)
{
    if (!e) return;
    e->value = 0.0f;
    e->level = mna_clampf(level, 0.0f, 4.0f);
    e->stage = MNA_ENV_ATTACK;
}

void mna_env_retrigger(mna_env_t *e, float level)
{
    if (!e) return;
    e->level = mna_clampf(level, 0.0f, 4.0f);
    e->stage = MNA_ENV_ATTACK;
}

float mna_env_tick(mna_env_t *e)
{
    if (!e) return 0.0f;
    if (e->stage == MNA_ENV_ATTACK) {
        /* Target slightly above peak for crisp exponential attack */
        float target = e->level * 1.05f;
        e->value += (target - e->value) * e->attack_coeff;
        if (e->value >= e->level) {
            e->value = e->level;
            e->stage = MNA_ENV_DECAY;
        }
    } else if (e->stage == MNA_ENV_DECAY) {
        e->value = mna_flush_denormal(e->value * e->decay_coeff);
        if (e->value < 1e-5f) {
            e->value = 0.0f;
            e->stage = MNA_ENV_IDLE;
        }
    }
    return e->value;
}

void mna_adsr_init(mna_adsr_t *e)
{
    if (!e) return;
    memset(e, 0, sizeof(*e));
    e->atk_inc = 0.01f;
    e->dec_mul = 0.999f;
    e->sus_lvl = 0.7f;
    e->rel_mul = 0.999f;
}

void mna_adsr_set(mna_adsr_t *e, float atk_s, float dec_s, float sus, float rel_s, float sr)
{
    if (!e || sr <= 0.0f) return;
    float a = mna_clampf(atk_s, 0.0005f, 4.0f);
    float d = mna_clampf(dec_s, 0.005f, 6.0f);
    float r = mna_clampf(rel_s, 0.005f, 6.0f);
    e->atk_inc = 1.0f / (a * sr);
    e->dec_mul = expf(-4.6f / (d * sr));
    e->sus_lvl = mna_clampf(sus, 0.0f, 1.0f);
    e->rel_mul = expf(-4.6f / (r * sr));
}

void mna_adsr_gate(mna_adsr_t *e, bool on)
{
    if (!e) return;
    if (on) {
        e->stage = 1u;
    } else if (e->stage != 0u) {
        e->stage = 4u;
    }
}

float mna_adsr_tick(mna_adsr_t *e)
{
    if (!e) return 0.0f;
    switch (e->stage) {
    case 0u:
        return 0.0f;
    case 1u:
        e->val += e->atk_inc;
        if (e->val >= 1.0f) {
            e->val = 1.0f;
            e->stage = 2u;
        }
        return e->val;
    case 2u:
        e->val = e->sus_lvl + (e->val - e->sus_lvl) * e->dec_mul;
        if (e->val <= e->sus_lvl + 0.0005f) {
            e->val = e->sus_lvl;
            e->stage = (e->sus_lvl > 0.0005f) ? 3u : 0u;
        }
        return e->val;
    case 3u:
        return e->sus_lvl;
    default:
        e->val = mna_flush_denormal(e->val * e->rel_mul);
        if (e->val < 0.0003f) {
            e->val = 0.0f;
            e->stage = 0u;
        }
        return e->val;
    }
}
