/* MOONLOFI Track 1: 100% Synthesized Dusty Vinyl / Tape 6-Piece Drum Kits
 * Kits: SP-DUST 12B, RAINY ROOM, VINYL BRUSH, TAPE CRUNCH, COZY POCKET, LO-FI 808
 * Macros: K1:TUNE, K2:DCAY, K3:PNCH, K4:DUST
 * Zero samples, zero divisions in per-sample loops, native 44.118 kHz ready. */
#include "mlf/voices.h"
#include <string.h>

static const float k_hat_freqs[6] = {
    205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f
};

void mlf_drums_init(mlf_drums_t *d, float sr)
{
    if (!d) return;
    memset(d, 0, sizeof(*d));
    d->sr = (sr > 8000.0f) ? sr : 44118.0f;
    d->rng = 0x10F1D801u;
    mlf_svf_reset(&d->snare_filt);
    mlf_svf_reset(&d->clap_filt);
    mlf_svf_reset(&d->hat_bp);
    mlf_svf_reset(&d->rim_filt);
    mlf_onepole_reset(&d->hat_hp);
    mlf_onepole_reset(&d->dust_lp);

    mlf_svf_set(&d->snare_filt, 1900.0f, 0.24f, d->sr);
    mlf_svf_set(&d->clap_filt, 980.0f, 0.40f, d->sr);
    mlf_svf_set(&d->hat_bp, 6200.0f, 0.32f, d->sr);
    mlf_svf_set(&d->rim_filt, 1550.0f, 0.50f, d->sr);
    mlf_onepole_set_hp(&d->hat_hp, 6400.0f, d->sr);
    mlf_onepole_set_lp(&d->dust_lp, 7600.0f, d->sr);
}

void mlf_drums_trigger(mlf_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mlf_track_cfg_t *cfg)
{
    if (!d || !cfg || mask == 0u) return;

    uint8_t kit = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float tune_n   = ((float)cfg->p[0] - 50.0f) * 0.02f;
    float tune_mul = 1.0f + tune_n * 0.28f;
    float decay_n  = (float)cfg->p[1] * 0.01f;
    float punch_n  = (float)cfg->p[2] * 0.01f;
    float base_v   = mlf_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);
    float inv_sr   = 1.0f / d->sr;

    /* 1. KICK (warm lo-fi thump) */
    if (mask & MLF_DRUM_BIT_KICK) {
        float acc = (accent_mask & MLF_DRUM_BIT_KICK) ? 1.16f : 1.0f;
        float f0 = 55.0f;
        float dec_s = 0.20f;
        float p_dec = 0.030f;
        switch (kit) {
        case MLF_KIT_SP_DUST_12B: f0 = 57.0f; dec_s = 0.17f + 0.22f * decay_n; p_dec = 0.026f; break;
        case MLF_KIT_RAINY_ROOM:  f0 = 54.0f; dec_s = 0.20f + 0.24f * decay_n; p_dec = 0.034f; break;
        case MLF_KIT_VINYL_BRUSH: f0 = 62.0f; dec_s = 0.16f + 0.18f * decay_n; p_dec = 0.030f; break;
        case MLF_KIT_TAPE_CRUNCH: f0 = 56.0f; dec_s = 0.19f + 0.24f * decay_n; p_dec = 0.024f; break;
        case MLF_KIT_COZY_POCKET: f0 = 55.0f; dec_s = 0.18f + 0.22f * decay_n; p_dec = 0.028f; break;
        default:                  f0 = 48.5f; dec_s = 0.34f + 0.58f * decay_n; p_dec = 0.042f; break; /* LO-FI 808 */
        }
        d->kick_active = 1u;
        d->kick_phase = 0.0f;
        d->kick_amp = 1.0f;
        d->kick_amp_mul = expf(-4.6f * inv_sr / dec_s);
        d->kick_pitch_env = 1.0f;
        d->kick_pitch_mul = expf(-4.6f * inv_sr / p_dec);
        d->kick_click_env = 0.24f + 0.52f * punch_n;
        d->kick_base_hz = mlf_clampf(f0 * tune_mul, 34.0f, 92.0f);
        d->kick_vel = mlf_clampf(base_v * acc, 0.20f, 1.22f);
    }

    /* 2. SNARE (dusty warm body + brushed / crunchy snare wires) */
    if (mask & MLF_DRUM_BIT_SNARE) {
        float acc = (accent_mask & MLF_DRUM_BIT_SNARE) ? 1.15f : 1.0f;
        float b_dec = 0.085f + 0.10f * decay_n;
        float n_dec = (kit == MLF_KIT_VINYL_BRUSH) ? (0.17f + 0.24f * decay_n) : (0.11f + 0.20f * decay_n);
        float sn_fc = (kit == MLF_KIT_RAINY_ROOM) ? 1450.0f
                    : ((kit == MLF_KIT_VINYL_BRUSH) ? 2800.0f : 1950.0f);
        mlf_svf_set(&d->snare_filt, sn_fc * tune_mul, 0.24f, d->sr);
        d->snare_active = 1u;
        d->snare_p1 = 0.0f;
        d->snare_p2 = 0.0f;
        d->snare_body_env = 1.0f;
        d->snare_body_mul = expf(-4.6f * inv_sr / b_dec);
        d->snare_noise_env = 1.0f;
        d->snare_noise_mul = expf(-4.6f * inv_sr / n_dec);
        d->snare_vel = mlf_clampf(base_v * acc, 0.12f, 1.20f);
    }

    /* 3. CLAP (dusty layered room clap) */
    if (mask & MLF_DRUM_BIT_CLAP) {
        float acc = (accent_mask & MLF_DRUM_BIT_CLAP) ? 1.14f : 1.0f;
        float c_dec = 0.10f + 0.22f * decay_n;
        float c_fc = (kit == MLF_KIT_RAINY_ROOM) ? 880.0f : 1040.0f;
        mlf_svf_set(&d->clap_filt, c_fc * tune_mul, 0.42f, d->sr);
        d->clap_active = 1u;
        d->clap_age = 0u;
        d->clap_tail_env = 1.0f;
        d->clap_tail_mul = expf(-4.6f * inv_sr / c_dec);
        d->clap_vel = mlf_clampf(base_v * acc, 0.14f, 1.18f);
    }

    /* 4. CLOSED HI-HAT (chokes Open Hi-Hat smoothly) */
    if (mask & MLF_DRUM_BIT_CH) {
        float acc = (accent_mask & MLF_DRUM_BIT_CH) ? 1.18f : 1.0f;
        float ch_dec = 0.024f + 0.052f * decay_n;
        d->ch_active = 1u;
        d->ch_env = 1.0f;
        d->ch_mul = expf(-4.6f * inv_sr / ch_dec);
        d->ch_vel = mlf_clampf(base_v * acc, 0.10f, 1.12f);
        if (d->oh_active) {
            d->oh_choke_mul = expf(-4.6f * inv_sr / 0.004f);
        }
    }

    /* 5. OPEN HI-HAT */
    if (mask & MLF_DRUM_BIT_OH) {
        float acc = (accent_mask & MLF_DRUM_BIT_OH) ? 1.14f : 1.0f;
        float oh_dec = (kit == MLF_KIT_VINYL_BRUSH) ? (0.30f + 0.44f * decay_n) : (0.14f + 0.34f * decay_n);
        d->oh_active = 1u;
        d->oh_env = 1.0f;
        d->oh_mul = expf(-4.6f * inv_sr / oh_dec);
        d->oh_choke_mul = 1.0f;
        d->oh_vel = mlf_clampf(base_v * acc, 0.14f, 1.08f);
    }

    /* 6. RIM / COZY WOOD PERC */
    if (mask & MLF_DRUM_BIT_RIM) {
        float acc = (accent_mask & MLF_DRUM_BIT_RIM) ? 1.15f : 1.0f;
        float r_dec = 0.032f + 0.065f * decay_n;
        float r_fc = (kit == MLF_KIT_COZY_POCKET) ? 1320.0f : 1680.0f;
        mlf_svf_set(&d->rim_filt, r_fc * tune_mul, 0.54f, d->sr);
        d->rim_active = 1u;
        d->rim_p1 = 0.0f;
        d->rim_p2 = 0.0f;
        d->rim_env = 1.0f;
        d->rim_mul = expf(-4.6f * inv_sr / r_dec);
        d->rim_vel = mlf_clampf(base_v * acc, 0.14f, 1.15f);
    }
}

void mlf_drums_process(mlf_drums_t *d, const mlf_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!d || !cfg || !out_l || !out_r) return;

    if (!d->kick_active && !d->snare_active && !d->clap_active &&
        !d->ch_active && !d->oh_active && !d->rim_active) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        d->kick_env_out *= 0.85f;
        return;
    }

    uint8_t kit = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float tune_mul = 1.0f + ((float)cfg->p[0] - 50.0f) * 0.0056f;
    float punch_n  = (float)cfg->p[2] * 0.01f;
    float dust_n   = (float)cfg->p[3] * 0.01f;
    float inv_sr   = 1.0f / d->sr;

    float sn_inc1 = 178.0f * tune_mul * inv_sr;
    float sn_inc2 = 324.0f * tune_mul * inv_sr;
    float rim_inc1 = 440.0f * tune_mul * inv_sr;
    float rim_inc2 = 1480.0f * tune_mul * inv_sr;
    float hat_inc[6];
    float hat_scale = (kit == MLF_KIT_VINYL_BRUSH ? 1.08f : 0.96f) * tune_mul;
    for (int k = 0; k < 6; ++k) hat_inc[k] = k_hat_freqs[k] * hat_scale * inv_sr;

    /* Dusty 12-bit sampler decimation & warm tape LPF rolloff */
    uint8_t decim_step = 1u;
    if ((kit == MLF_KIT_SP_DUST_12B || kit == MLF_KIT_TAPE_CRUNCH) && dust_n > 0.25f) decim_step = 2u;
    else if (dust_n > 0.68f) decim_step = 2u;
    float lp_hz = (kit == MLF_KIT_RAINY_ROOM || kit == MLF_KIT_COZY_POCKET)
                ? (5600.0f - 2600.0f * dust_n)
                : (9800.0f - 4800.0f * dust_n);
    mlf_onepole_set_lp(&d->dust_lp, lp_hz, d->sr);

    float kick_sweep_hz = (kit == MLF_KIT_LOFI_808) ? 84.0f : (98.0f + 48.0f * punch_n);
    float click_mul = expf(-4.6f * inv_sr / 0.0038f);
    uint32_t burst_step = (uint32_t)(d->sr * 0.011f);
    float inv_burst_step = 1.0f / (float)(burst_step > 0u ? burst_step : 1u);
    float drive_gain = 1.0f + dust_n * 1.45f;

    for (uint32_t i = 0u; i < frames; ++i) {
        float sum_l = 0.0f;
        float sum_r = 0.0f;
        float noise = mlf_rng_bipolar(&d->rng);

        /* 1. KICK (strict mono anchor) */
        if (d->kick_active) {
            float f = d->kick_base_hz + kick_sweep_hz * d->kick_pitch_env;
            d->kick_phase += f * inv_sr;
            if (d->kick_phase >= 1.0f) d->kick_phase -= 1.0f;
            float body = mlf_sin_phase(d->kick_phase);
            if (kit != MLF_KIT_LOFI_808) {
                body = mlf_soft_clip(body * (1.10f + 0.30f * punch_n));
            }
            float click = (d->kick_click_env > 0.001f)
                        ? (noise * 0.28f + (d->kick_phase < 0.2f ? 0.42f : -0.16f)) * d->kick_click_env : 0.0f;
            float ks = (body * d->kick_amp + click * 0.38f) * d->kick_vel * 0.90f;
            sum_l += ks;
            sum_r += ks;

            d->kick_env_out = d->kick_amp * d->kick_vel;
            d->kick_amp *= d->kick_amp_mul;
            d->kick_pitch_env *= d->kick_pitch_mul;
            d->kick_click_env *= click_mul;
            if (d->kick_amp < 0.0005f) {
                d->kick_active = 0u;
                d->kick_amp = 0.0f;
                d->kick_env_out = 0.0f;
            }
        } else {
            d->kick_env_out *= 0.992f;
        }

        /* 2. SNARE */
        if (d->snare_active) {
            d->snare_p1 += sn_inc1; if (d->snare_p1 >= 1.0f) d->snare_p1 -= 1.0f;
            d->snare_p2 += sn_inc2; if (d->snare_p2 >= 1.0f) d->snare_p2 -= 1.0f;
            float tone = (mlf_sin_phase(d->snare_p1) + 0.45f * mlf_sin_phase(d->snare_p2)) * d->snare_body_env;
            float lp_s, bp_s, hp_s;
            mlf_svf_step(&d->snare_filt, noise, &lp_s, &bp_s, &hp_s);
            float wire = (kit == MLF_KIT_VINYL_BRUSH) ? (hp_s * 0.55f + bp_s * 0.45f)
                                                      : (bp_s * 0.65f + hp_s * 0.40f);
            float body_mix = (kit == MLF_KIT_VINYL_BRUSH) ? 0.20f : (0.50f + 0.22f * punch_n);
            float sn = (tone * body_mix + wire * d->snare_noise_env * 0.68f) * d->snare_vel * 0.74f;
            sum_l += sn * 0.97f;
            sum_r += sn * 1.03f;

            d->snare_body_env *= d->snare_body_mul;
            d->snare_noise_env *= d->snare_noise_mul;
            if (d->snare_noise_env < 0.0005f && d->snare_body_env < 0.0005f) {
                d->snare_active = 0u;
            }
        }

        /* 3. CLAP */
        if (d->clap_active) {
            float bp_c;
            mlf_svf_step(&d->clap_filt, noise, NULL, &bp_c, NULL);
            float burst = 0.0f;
            if (d->clap_age < burst_step * 3u) {
                uint32_t rem = d->clap_age % burst_step;
                burst = 1.0f - (float)rem * inv_burst_step;
                burst *= burst;
            } else {
                burst = d->clap_tail_env;
                d->clap_tail_env *= d->clap_tail_mul;
            }
            float cl = bp_c * burst * d->clap_vel * 0.70f;
            sum_l += cl * 1.08f;
            sum_r += cl * 0.92f;
            d->clap_age++;
            if (d->clap_age >= burst_step * 3u && d->clap_tail_env < 0.0006f) {
                d->clap_active = 0u;
            }
        }

        /* 4 & 5. HI-HATS (warm brushed/dusty hats + smooth choke) */
        if (d->ch_active || d->oh_active) {
            float metal = 0.0f;
            for (int k = 0; k < 6; ++k) {
                d->hat_ph[k] += hat_inc[k];
                if (d->hat_ph[k] >= 1.0f) d->hat_ph[k] -= 1.0f;
                metal += (d->hat_ph[k] < 0.48f) ? 0.166f : -0.166f;
            }
            float src = (kit == MLF_KIT_VINYL_BRUSH || kit == MLF_KIT_RAINY_ROOM)
                      ? (metal * 0.35f + noise * 0.65f)
                      : (metal * 0.60f + noise * 0.40f);
            float bp_h;
            mlf_svf_step(&d->hat_bp, src, NULL, &bp_h, NULL);
            float hi_h = mlf_onepole_hp(&d->hat_hp, bp_h + src * 0.18f);

            float ch_out = 0.0f, oh_out = 0.0f;
            if (d->ch_active) {
                ch_out = hi_h * d->ch_env * d->ch_vel * 0.44f;
                d->ch_env *= d->ch_mul;
                if (d->ch_env < 0.0005f) d->ch_active = 0u;
            }
            if (d->oh_active) {
                oh_out = hi_h * d->oh_env * d->oh_vel * 0.40f;
                d->oh_env *= d->oh_mul * d->oh_choke_mul;
                if (d->oh_env < 0.0005f) {
                    d->oh_active = 0u;
                    d->oh_choke_mul = 1.0f;
                }
            }
            sum_l += ch_out * 0.88f + oh_out * 1.12f;
            sum_r += ch_out * 1.12f + oh_out * 0.88f;
        }

        /* 6. RIM / COZY PERC */
        if (d->rim_active) {
            d->rim_p1 += rim_inc1; if (d->rim_p1 >= 1.0f) d->rim_p1 -= 1.0f;
            d->rim_p2 += rim_inc2; if (d->rim_p2 >= 1.0f) d->rim_p2 -= 1.0f;
            float sig = (d->rim_p1 < 0.5f ? 0.5f : -0.5f) + (d->rim_p2 < 0.5f ? 0.5f : -0.5f);
            float bp_r;
            mlf_svf_step(&d->rim_filt, sig + noise * 0.18f, NULL, &bp_r, NULL);
            float rm = bp_r * d->rim_env * d->rim_vel * 0.58f;
            sum_l += rm * 1.14f;
            sum_r += rm * 0.86f;
            d->rim_env *= d->rim_mul;
            if (d->rim_env < 0.0005f) d->rim_active = 0u;
        }

        /* Dusty 12-bit sample-hold + subtle vinyl grain + warm tape LPF */
        if (decim_step > 1u) {
            if (++d->hold_cnt >= decim_step) {
                d->hold_cnt = 0u;
                d->hold_l = sum_l;
            }
            sum_l = 0.62f * sum_l + 0.38f * d->hold_l;
            sum_r = 0.62f * sum_r + 0.38f * d->hold_l;
        }
        if (dust_n > 0.10f) {
            sum_l = mlf_soft_clip(sum_l * drive_gain);
            sum_r = mlf_soft_clip(sum_r * drive_gain);
        }
        sum_l = mlf_onepole_lp(&d->dust_lp, sum_l);
        sum_r = sum_r * 0.82f + sum_l * 0.18f;

        out_l[i] = mlf_sanitize(sum_l);
        out_r[i] = mlf_sanitize(sum_r);
    }
}
