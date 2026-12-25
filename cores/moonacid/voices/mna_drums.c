/* MOONACID v2.0 Track 1: 100% Synthesized Acid Techno/House 808/909 6-Piece Drum Kit
 * 6 Kits: 909 TECHNO, 808 ELECTRO, ACID HOUSE, RAVE BREAK, INDUSTRIAL, MINIMAL 909
 * Zero samples, zero per-sample float divisions, active-voice gating for low FM-1 CPU. */
#include "mna/voices.h"
#include <math.h>
#include <string.h>

/* Classic 6 inharmonic metallic frequencies for 808/909 hi-hats & cymbals */
static const float k_hat_freqs[6] = {
    205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f
};

void mna_drums_init(mna_drums_t *d, float sr)
{
    if (!d) return;
    memset(d, 0, sizeof(*d));
    d->sr = (sr > 8000.0f) ? sr : 44118.0f;
    d->rng = 0x90980831u;
    mna_svf_init(&d->snare_filt);
    mna_svf_init(&d->clap_filt);
    mna_svf_init(&d->hat_bp);
    mna_svf_init(&d->ride_filt);
    mna_onepole_init(&d->hat_hp);
    mna_onepole_init(&d->grit_lp);

    mna_svf_set_res(&d->snare_filt, 2500.0f, 0.28f, d->sr);
    mna_svf_set_res(&d->clap_filt,  1120.0f, 0.45f, d->sr);
    mna_svf_set_res(&d->hat_bp,     7400.0f, 0.36f, d->sr);
    mna_svf_set_res(&d->ride_filt,  5400.0f, 0.55f, d->sr);
    mna_onepole_set(&d->hat_hp,     7800.0f, d->sr);
    mna_onepole_set(&d->grit_lp,    13000.0f, d->sr);
}

void mna_drums_trigger(mna_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mna_track_cfg_t *cfg)
{
    if (!d || !cfg || mask == 0u) return;

    uint8_t raw_k = cfg->preset % MNA_NUM_PRESETS;
    uint8_t kit   = raw_k % 6u;
    uint8_t bank  = raw_k / 6u;
    float tune_n  = ((float)cfg->p[0] - 50.0f) * 0.02f + ((bank == 1u) ? -0.14f : ((bank == 2u) ? 0.14f : 0.0f));
    float tune_mul = 1.0f + tune_n * 0.28f;
    float decay_n = (float)cfg->p[1] * 0.01f;
    float punch_n = (float)cfg->p[2] * 0.01f;
    float base_v  = mna_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);
    float inv_sr  = 1.0f / d->sr;

    /* 1. KICK (808 sub boom vs 909 punchy club thump) */
    if (mask & MNA_DRUM_BIT_KICK) {
        float acc = (accent_mask & MNA_DRUM_BIT_KICK) ? 1.18f : 1.0f;
        float f0 = 52.0f;
        float dec_s = 0.24f;
        float p_dec = 0.024f;
        switch (kit) {
        case MNA_KIT_909_TECHNO:  f0 = 54.0f; dec_s = 0.18f + 0.26f * decay_n; p_dec = 0.020f; break;
        case MNA_KIT_808_ELECTRO: f0 = 48.0f; dec_s = 0.32f + 0.62f * decay_n; p_dec = 0.036f; break;
        case MNA_KIT_ACID_HOUSE:  f0 = 51.0f; dec_s = 0.22f + 0.34f * decay_n; p_dec = 0.026f; break;
        case MNA_KIT_RAVE_BREAK:  f0 = 58.0f; dec_s = 0.16f + 0.22f * decay_n; p_dec = 0.018f; break;
        case MNA_KIT_INDUSTRIAL:  f0 = 50.0f; dec_s = 0.22f + 0.38f * decay_n; p_dec = 0.024f; break;
        default:                  f0 = 56.0f; dec_s = 0.14f + 0.18f * decay_n; p_dec = 0.016f; break;
        }
        d->kick_active    = 1u;
        d->kick_phase     = 0.0f;
        d->kick_amp       = 1.0f;
        d->kick_amp_mul   = expf(-4.6f * inv_sr / dec_s);
        d->kick_pitch_env = 1.0f;
        d->kick_pitch_mul = expf(-4.6f * inv_sr / p_dec);
        d->kick_click_env = 0.32f + 0.68f * punch_n;
        d->kick_base_hz   = mna_clampf(f0 * tune_mul, 34.0f, 92.0f);
        d->kick_vel       = mna_clampf(base_v * acc, 0.2f, 1.25f);
    }

    /* 2. SNARE */
    if (mask & MNA_DRUM_BIT_SNARE) {
        float acc = (accent_mask & MNA_DRUM_BIT_SNARE) ? 1.18f : 1.0f;
        float b_dec = (kit == MNA_KIT_RAVE_BREAK) ? (0.10f + 0.14f * decay_n) : (0.06f + 0.09f * decay_n);
        float n_dec = (kit == MNA_KIT_INDUSTRIAL) ? (0.14f + 0.24f * decay_n) : (0.09f + 0.16f * decay_n);
        float sn_fc = 2100.0f;
        if (kit == MNA_KIT_808_ELECTRO) sn_fc = 2500.0f;
        else if (kit == MNA_KIT_INDUSTRIAL) sn_fc = 1450.0f;
        else if (kit == MNA_KIT_MINIMAL_909) sn_fc = 1850.0f;
        else if (kit == MNA_KIT_RAVE_BREAK) sn_fc = 2250.0f;
        mna_svf_set_res(&d->snare_filt, sn_fc * tune_mul, 0.24f, d->sr);
        d->snare_active    = 1u;
        d->snare_p1        = 0.0f;
        d->snare_p2        = 0.0f;
        d->snare_body_env  = 1.0f;
        d->snare_body_mul  = expf(-4.6f * inv_sr / b_dec);
        d->snare_noise_env = 1.0f;
        d->snare_noise_mul = expf(-4.6f * inv_sr / n_dec);
        d->snare_vel       = mna_clampf(base_v * acc, 0.12f, 1.25f);
    }

    /* 3. CLAP (classic 909/808 multi-burst handclap) */
    if (mask & MNA_DRUM_BIT_CLAP) {
        float acc = (accent_mask & MNA_DRUM_BIT_CLAP) ? 1.16f : 1.0f;
        float c_dec = (kit == MNA_KIT_MINIMAL_909) ? (0.06f + 0.12f * decay_n) : (0.09f + 0.20f * decay_n);
        float c_fc  = (kit == MNA_KIT_808_ELECTRO) ? 1180.0f : ((kit == MNA_KIT_INDUSTRIAL) ? 880.0f : 1040.0f);
        mna_svf_set_res(&d->clap_filt, c_fc * tune_mul, 0.38f, d->sr);
        d->clap_active   = 1u;
        d->clap_age      = 0u;
        d->clap_tail_env = 1.0f;
        d->clap_tail_mul = expf(-4.6f * inv_sr / c_dec);
        d->clap_vel      = mna_clampf(base_v * acc, 0.15f, 1.2f);
    }

    /* 4. CLOSED HI-HAT (smoothly chokes Open Hi-Hat) */
    if (mask & MNA_DRUM_BIT_CH) {
        float acc = (accent_mask & MNA_DRUM_BIT_CH) ? 1.18f : 1.0f;
        float ch_dec = (kit == MNA_KIT_MINIMAL_909) ? (0.015f + 0.032f * decay_n) : (0.022f + 0.048f * decay_n);
        float h_fc = (kit == MNA_KIT_INDUSTRIAL) ? 5600.0f : ((kit == MNA_KIT_808_ELECTRO) ? 6800.0f : 6400.0f);
        mna_svf_set_res(&d->hat_bp, h_fc * tune_mul, 0.30f, d->sr);
        mna_onepole_set(&d->hat_hp, h_fc * 0.92f, d->sr);
        d->ch_active = 1u;
        d->ch_env    = 1.0f;
        d->ch_mul    = expf(-4.6f * inv_sr / ch_dec);
        d->ch_vel    = mna_clampf(base_v * acc, 0.10f, 1.10f);
        if (d->oh_active) {
            d->oh_choke_mul = expf(-4.6f * inv_sr / 0.004f);
        }
    }

    /* 5. OPEN HI-HAT */
    if (mask & MNA_DRUM_BIT_OH) {
        float acc = (accent_mask & MNA_DRUM_BIT_OH) ? 1.15f : 1.0f;
        float oh_dec = (kit == MNA_KIT_MINIMAL_909) ? (0.09f + 0.18f * decay_n) : (0.14f + 0.30f * decay_n);
        d->oh_active    = 1u;
        d->oh_env       = 1.0f;
        d->oh_mul       = expf(-4.6f * inv_sr / oh_dec);
        d->oh_choke_mul = 1.0f;
        d->oh_vel       = mna_clampf(base_v * acc, 0.15f, 1.05f);
    }

    /* 6. 909 RIDE / 808 COWBELL / INDUSTRIAL PERC (warm & non-piercing) */
    if (mask & MNA_DRUM_BIT_RIDE) {
        float acc = (accent_mask & MNA_DRUM_BIT_RIDE) ? 1.15f : 1.0f;
        float r_dec = (kit == MNA_KIT_808_ELECTRO) ? (0.07f + 0.14f * decay_n) : (0.14f + 0.30f * decay_n);
        float r_fc  = (kit == MNA_KIT_808_ELECTRO) ? 1050.0f : ((kit == MNA_KIT_INDUSTRIAL) ? 3200.0f : 4400.0f);
        mna_svf_set_res(&d->ride_filt, r_fc * tune_mul, 0.42f, d->sr);
        d->ride_active = 1u;
        d->ride_p1     = 0.0f;
        d->ride_p2     = 0.0f;
        d->ride_env    = 1.0f;
        d->ride_mul    = expf(-4.6f * inv_sr / r_dec);
        d->ride_vel    = mna_clampf(base_v * acc, 0.15f, 1.05f);
    }
}

void mna_drums_process(mna_drums_t *d, const mna_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!d || !cfg || !out_l || !out_r) return;

    if (!d->kick_active && !d->snare_active && !d->clap_active &&
        !d->ch_active && !d->oh_active && !d->ride_active) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        d->kick_env_out *= 0.85f;
        return;
    }

    uint8_t raw_k  = cfg->preset % MNA_NUM_PRESETS;
    uint8_t kit    = raw_k % 6u;
    uint8_t bank   = raw_k / 6u;
    float tune_mul = 1.0f + (((float)cfg->p[0] - 50.0f) * 0.0056f) + ((bank == 1u) ? -0.08f : ((bank == 2u) ? 0.08f : 0.0f));
    float punch_n  = (float)cfg->p[2] * 0.01f;
    float grit_n   = (float)cfg->p[3] * 0.01f;
    float inv_sr   = 1.0f / d->sr;

    float sn_inc1   = ((kit == MNA_KIT_INDUSTRIAL) ? 148.0f : ((kit == MNA_KIT_RAVE_BREAK) ? 168.0f : 192.0f)) * tune_mul * inv_sr;
    float sn_inc2   = ((kit == MNA_KIT_INDUSTRIAL) ? 254.0f : ((kit == MNA_KIT_RAVE_BREAK) ? 298.0f : 344.0f)) * tune_mul * inv_sr;
    float ride_inc1 = ((kit == MNA_KIT_808_ELECTRO) ? 540.0f : ((kit == MNA_KIT_INDUSTRIAL) ? 920.0f : 1480.0f)) * tune_mul * inv_sr;
    float ride_inc2 = ((kit == MNA_KIT_808_ELECTRO) ? 800.0f : ((kit == MNA_KIT_INDUSTRIAL) ? 1370.0f : 2310.0f)) * tune_mul * inv_sr;
    float hat_inc[6];
    float hat_scale = (kit == MNA_KIT_909_TECHNO || kit == MNA_KIT_MINIMAL_909 ? 1.16f : ((kit == MNA_KIT_INDUSTRIAL) ? 0.84f : 1.0f)) * tune_mul;
    for (int k = 0; k < 6; ++k) hat_inc[k] = k_hat_freqs[k] * hat_scale * inv_sr;

    uint8_t decim_step = (kit == MNA_KIT_INDUSTRIAL && grit_n > 0.45f) ? 2u : ((grit_n > 0.82f) ? 2u : 1u);
    float lp_hz = 12800.0f - 5200.0f * grit_n;
    mna_onepole_set(&d->grit_lp, lp_hz, d->sr);

    float kick_sweep_hz = (kit == MNA_KIT_808_ELECTRO) ? 88.0f : (135.0f + 75.0f * punch_n);
    float click_mul = expf(-4.6f * inv_sr / 0.0028f);
    uint32_t burst_step = (uint32_t)(d->sr * 0.0095f);
    float inv_burst_step = 1.0f / (float)(burst_step > 0u ? burst_step : 1u);
    float drive_gain = 1.0f + grit_n * (kit == MNA_KIT_INDUSTRIAL ? 2.6f : 1.5f);

    for (uint32_t i = 0u; i < frames; ++i) {
        float sum_l = 0.0f;
        float sum_r = 0.0f;
        float noise = mna_rng_bipolar(&d->rng);

        /* 1. KICK (strict mono anchor) */
        if (d->kick_active) {
            float f = d->kick_base_hz + kick_sweep_hz * d->kick_pitch_env;
            d->kick_phase += f * inv_sr;
            if (d->kick_phase >= 1.0f) d->kick_phase -= 1.0f;
            float body = mna_fast_sin_phase(d->kick_phase);
            if (kit != MNA_KIT_808_ELECTRO) {
                body = mna_soft_clip(body * (1.18f + 0.45f * punch_n));
            }
            float click = (d->kick_click_env > 0.001f)
                        ? (noise * 0.30f + (d->kick_phase < 0.18f ? 0.65f : -0.25f)) * d->kick_click_env
                        : 0.0f;
            float ks = (body * d->kick_amp + click * 0.48f) * d->kick_vel * 0.94f;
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
            float tone = (mna_fast_sin_phase(d->snare_p1) + 0.48f * mna_fast_sin_phase(d->snare_p2)) * d->snare_body_env;
            float bp_s, hp_s;
            mna_svf_tick(&d->snare_filt, noise, NULL, &bp_s, &hp_s);
            float wire = bp_s * 0.68f + hp_s * 0.20f;
            float sn = (tone * (0.50f + 0.26f * punch_n) + wire * d->snare_noise_env * 0.66f) * d->snare_vel * 0.74f;
            sum_l += sn * 0.97f;
            sum_r += sn * 1.03f;

            d->snare_body_env *= d->snare_body_mul;
            d->snare_noise_env *= d->snare_noise_mul;
            if (d->snare_noise_env < 0.0005f && d->snare_body_env < 0.0005f) d->snare_active = 0u;
        }

        /* 3. CLAP */
        if (d->clap_active) {
            float bp_c;
            mna_svf_tick(&d->clap_filt, noise, NULL, &bp_c, NULL);
            float burst = 0.0f;
            if (d->clap_age < burst_step * 3u) {
                uint32_t rem = d->clap_age % burst_step;
                burst = 1.0f - (float)rem * inv_burst_step;
                burst *= burst;
            } else {
                burst = d->clap_tail_env;
                d->clap_tail_env *= d->clap_tail_mul;
            }
            float cl = bp_c * burst * d->clap_vel * 0.76f;
            sum_l += cl * 1.08f;
            sum_r += cl * 0.92f;
            d->clap_age++;
            if (d->clap_age >= burst_step * 3u && d->clap_tail_env < 0.0006f) d->clap_active = 0u;
        }

        /* 4 & 5. HI-HATS (6-osc Schmitt bank + choke) */
        if (d->ch_active || d->oh_active) {
            float metal = 0.0f;
            for (int k = 0; k < 6; ++k) {
                d->hat_ph[k] += hat_inc[k];
                if (d->hat_ph[k] >= 1.0f) d->hat_ph[k] -= 1.0f;
                metal += (d->hat_ph[k] < 0.48f) ? 0.166f : -0.166f;
            }
            float src = metal * 0.62f + noise * 0.38f;
            float bp_h;
            mna_svf_tick(&d->hat_bp, src, NULL, &bp_h, NULL);
            float hi_h = mna_onepole_hp(&d->hat_hp, bp_h);

            float ch_out = 0.0f, oh_out = 0.0f;
            if (d->ch_active) {
                ch_out = hi_h * d->ch_env * d->ch_vel * 0.38f;
                d->ch_env *= d->ch_mul;
                if (d->ch_env < 0.0005f) d->ch_active = 0u;
            }
            if (d->oh_active) {
                oh_out = hi_h * d->oh_env * d->oh_vel * 0.36f;
                d->oh_env *= d->oh_mul * d->oh_choke_mul;
                if (d->oh_env < 0.0005f) {
                    d->oh_active = 0u;
                    d->oh_choke_mul = 1.0f;
                }
            }
            sum_l += ch_out * 0.88f + oh_out * 1.12f;
            sum_r += ch_out * 1.12f + oh_out * 0.88f;
        }

        /* 6. 909 RIDE / 808 COWBELL */
        if (d->ride_active) {
            d->ride_p1 += ride_inc1; if (d->ride_p1 >= 1.0f) d->ride_p1 -= 1.0f;
            d->ride_p2 += ride_inc2; if (d->ride_p2 >= 1.0f) d->ride_p2 -= 1.0f;
            float sig = (d->ride_p1 < 0.5f ? 0.5f : -0.5f) + (d->ride_p2 < 0.5f ? 0.5f : -0.5f);
            float bp_r, hp_r;
            mna_svf_tick(&d->ride_filt, sig + noise * 0.30f, NULL, &bp_r, &hp_r);
            float rm = ((kit == MNA_KIT_808_ELECTRO) ? bp_r : (bp_r * 0.78f + hp_r * 0.14f)) * d->ride_env * d->ride_vel * 0.32f;
            sum_l += rm * 1.14f;
            sum_r += rm * 0.86f;
            d->ride_env *= d->ride_mul;
            if (d->ride_env < 0.0005f) d->ride_active = 0u;
        }

        /* Kit Grit / Industrial crunch */
        if (decim_step > 1u) {
            if (++d->hold_cnt >= decim_step) {
                d->hold_cnt = 0u;
                d->hold_l = sum_l;
            }
            sum_l = 0.65f * sum_l + 0.35f * d->hold_l;
            sum_r = 0.65f * sum_r + 0.35f * d->hold_l;
        }
        if (grit_n > 0.08f) {
            sum_l = mna_soft_clip(sum_l * drive_gain);
            sum_r = mna_soft_clip(sum_r * drive_gain);
        }
        sum_l = mna_onepole_lp(&d->grit_lp, sum_l);
        sum_r = sum_l * 0.18f + mna_clampf(sum_r, -1.2f, 1.2f) * 0.82f;

        out_l[i] = mna_sanitize(sum_l);
        out_r[i] = mna_sanitize(sum_r);
    }
}
