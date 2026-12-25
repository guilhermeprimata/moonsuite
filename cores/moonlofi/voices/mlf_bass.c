/* MOONLOFI Track 2: Warm Round Lo-Fi Bass (Strict Mono <120 Hz + Kick Sidechain Breathing)
 * Presets: UPRIGHT WRM, TAPE SUB, DUSTY MOOG, VELVET SINE, RHODES LOW, VHS BASS
 * Macros: K1:CUTF, K2:GLID, K3:WARM, K4:DCAY */
#include "mlf/voices.h"
#include <string.h>

void mlf_bass_init(mlf_bass_t *b, float sr)
{
    if (!b) return;
    memset(b, 0, sizeof(*b));
    b->sr = (sr > 8000.0f) ? sr : 44118.0f;
    b->cur_hz = 55.0f;
    b->target_hz = 55.0f;
    mlf_adsr_init(&b->amp_env);
    mlf_adsr_init(&b->flt_env);
    mlf_svf_reset(&b->flt);
    mlf_onepole_reset(&b->sub_dc);
    mlf_onepole_reset(&b->warm_hp);
    mlf_onepole_set_hp(&b->sub_dc, 24.0f, b->sr);
    mlf_onepole_set_hp(&b->warm_hp, 110.0f, b->sr);
}

void mlf_bass_note_on(mlf_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mlf_track_cfg_t *cfg)
{
    if (!b || !cfg) return;
    uint8_t clamped = midi_note;
    while (clamped < 28u) clamped = (uint8_t)(clamped + 12u);
    while (clamped > 48u) clamped = (uint8_t)(clamped - 12u);

    uint8_t pr = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float glide_n = (float)cfg->p[1] * 0.01f;
    float decay_n = (float)cfg->p[3] * 0.01f;
    float hz = mlf_midi_to_hz((float)clamped);

    b->cur_note = clamped;
    b->target_hz = hz;
    if (!slide || !b->active) {
        b->cur_hz = hz;
    }
    float glide_s = slide ? (0.040f + 0.220f * glide_n) : (0.005f + 0.035f * glide_n);
    b->glide_coeff = 1.0f - expf(-1.0f / (glide_s * b->sr));

    b->vel = mlf_clampf((float)vel * (1.0f / 127.0f), 0.20f, 1.0f);
    b->active = 1u;
    b->gate = 1u;

    /* Cozy Lo-Fi envelopes per preset */
    float atk_s = (pr == MLF_BASS_TAPE_SUB || pr == MLF_BASS_VELVET_SINE) ? 0.010f : 0.003f;
    float dec_s = (pr == MLF_BASS_UPRIGHT_WRM || pr == MLF_BASS_RHODES_LOW)
                ? (0.24f + 0.72f * decay_n)
                : (0.22f + 1.15f * decay_n);
    float sus   = (pr == MLF_BASS_UPRIGHT_WRM) ? (0.18f + 0.25f * decay_n) : (0.52f + 0.30f * decay_n);
    float rel_s = 0.09f + 0.08f * decay_n;

    mlf_adsr_set(&b->amp_env, atk_s, dec_s, sus, rel_s, b->sr);
    mlf_adsr_set(&b->flt_env, 0.003f, 0.14f + 0.30f * decay_n, 0.16f, 0.08f, b->sr);

    if (!slide || b->amp_env.stage == 0u) {
        mlf_adsr_gate(&b->amp_env, true);
        mlf_adsr_gate(&b->flt_env, true);
        b->pluck_env = 1.0f;
        b->pluck_mul = expf(-4.6f / (0.042f * b->sr));
    }
}

void mlf_bass_note_off(mlf_bass_t *b)
{
    if (!b) return;
    b->gate = 0u;
    mlf_adsr_gate(&b->amp_env, false);
    mlf_adsr_gate(&b->flt_env, false);
}

void mlf_bass_process(mlf_bass_t *b, const mlf_track_cfg_t *cfg, float *out_mono, uint32_t frames)
{
    if (!b || !cfg || !out_mono) return;
    if (!b->active || b->amp_env.stage == 0u) {
        memset(out_mono, 0, frames * sizeof(float));
        b->active = 0u;
        return;
    }

    uint8_t pr = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float cut_n  = (float)cfg->p[0] * 0.01f;
    float warm_n = (float)cfg->p[2] * 0.01f;
    float inv_sr = 1.0f / b->sr;

    /* Warm, rounded Lo-Fi cutoff curves */
    float base_fc = 85.0f + cut_n * cut_n * 1150.0f;
    if (pr == MLF_BASS_TAPE_SUB || pr == MLF_BASS_VELVET_SINE) {
        base_fc = 72.0f + cut_n * 380.0f;
    }
    float res = (pr == MLF_BASS_DUSTY_MOOG) ? 0.22f : 0.10f;
    float env_mod_hz = (pr == MLF_BASS_DUSTY_MOOG || pr == MLF_BASS_UPRIGHT_WRM) ? (base_fc * 1.4f) : (base_fc * 0.55f);

    float lfo_inc = 0.55f * inv_sr; /* Gentle VHS tape drift */
    float sat_drive = 1.0f + warm_n * 3.8f;
    float sat_blend = warm_n * 0.48f;
    float dt = mlf_clampf(b->cur_hz * inv_sr, 0.0002f, 0.35f);
    float inv_dt = 1.0f / dt;

    for (uint32_t i = 0u; i < frames; ++i) {
        float amp = mlf_adsr_process(&b->amp_env);
        float fenv = mlf_adsr_process(&b->flt_env);

        b->cur_hz += (b->target_hz - b->cur_hz) * b->glide_coeff;
        float hz = b->cur_hz;
        if (pr == MLF_BASS_VHS_BASS) {
            hz *= (1.0f + 0.0035f * mlf_sin_phase(b->lfo_ph));
        }

        if ((i & 31u) == 0u) {
            float fc = base_fc + env_mod_hz * fenv;
            mlf_svf_set(&b->flt, fc, res, b->sr);
            dt = mlf_clampf(hz * inv_sr, 0.0002f, 0.35f);
            inv_dt = 1.0f / dt;
        } else {
            dt = mlf_clampf(hz * inv_sr, 0.0002f, 0.35f);
        }
        b->lfo_ph += lfo_inc;
        if (b->lfo_ph >= 1.0f) b->lfo_ph -= 1.0f;

        b->ph1 += dt;
        if (b->ph1 >= 1.0f) b->ph1 -= 1.0f;
        float sub = mlf_sin_phase(b->ph1);
        float osc = sub;

        switch (pr) {
        case MLF_BASS_UPRIGHT_WRM: {
            /* Woody acoustic upright: round sine + warm triangle body + short finger pluck */
            float tri = 4.0f * (b->ph1 < 0.5f ? b->ph1 : (1.0f - b->ph1)) - 1.0f;
            b->ph2 += dt * 2.0f; if (b->ph2 >= 1.0f) b->ph2 -= 1.0f;
            float woody = mlf_sin_phase(b->ph2) * (0.20f + 0.38f * b->pluck_env);
            osc = sub * 0.58f + tri * 0.34f + woody * 0.30f;
            b->pluck_env *= b->pluck_mul;
            break;
        }
        case MLF_BASS_TAPE_SUB: {
            b->ph2 += dt * 2.0f; if (b->ph2 >= 1.0f) b->ph2 -= 1.0f;
            osc = sub * 0.82f + mlf_sin_phase(b->ph2) * (0.14f + 0.14f * warm_n);
            break;
        }
        case MLF_BASS_DUSTY_MOOG: {
            float saw = (2.0f * b->ph1 - 1.0f) - mlf_polyblep(b->ph1, dt, inv_dt);
            float sqr = (b->ph1 < 0.5f ? 0.55f : -0.55f);
            osc = saw * 0.48f + sqr * 0.24f + sub * 0.48f;
            break;
        }
        case MLF_BASS_VELVET_SINE: {
            float tri = 4.0f * (b->ph1 < 0.5f ? b->ph1 : (1.0f - b->ph1)) - 1.0f;
            osc = sub * 0.78f + tri * 0.24f;
            break;
        }
        case MLF_BASS_RHODES_LOW: {
            b->ph2 += dt * 3.0f; if (b->ph2 >= 1.0f) b->ph2 -= 1.0f;
            float tine = mlf_sin_phase(b->ph2) * b->pluck_env * 0.36f;
            osc = sub * 0.72f + tine;
            b->pluck_env *= b->pluck_mul;
            break;
        }
        default: { /* MLF_BASS_VHS_BASS */
            b->ph2 += dt * 1.004f; if (b->ph2 >= 1.0f) b->ph2 -= 1.0f;
            float tri1 = 4.0f * (b->ph1 < 0.5f ? b->ph1 : (1.0f - b->ph1)) - 1.0f;
            float saw2 = 2.0f * b->ph2 - 1.0f;
            osc = sub * 0.54f + tri1 * 0.28f + saw2 * 0.22f;
            break;
        }
        }

        float lp;
        mlf_svf_step(&b->flt, osc, &lp, NULL, NULL);

        /* Clean mono sub + parallel warm harmonics above 110 Hz */
        float clean_sub = mlf_onepole_hp(&b->sub_dc, lp);
        float out = clean_sub;
        if (warm_n > 0.04f) {
            float dirty = mlf_soft_clip(clean_sub * sat_drive);
            float upper_warm = mlf_onepole_hp(&b->warm_hp, dirty);
            out = clean_sub * (1.0f - 0.22f * sat_blend) + upper_warm * sat_blend * 1.12f;
        }

        out_mono[i] = mlf_sanitize(out * amp * b->vel * 0.90f);
    }

    if (b->amp_env.stage == 0u) {
        b->active = 0u;
    }
}
