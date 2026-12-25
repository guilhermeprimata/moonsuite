/* MOONACID v2.0 Track 4: RAVE HI (2-Voice Warehouse/Detroit Chords, Stabs, Laser Bells & Arps)
 * 6 Presets: RAVE STAB, DETROIT PAD, WAREHOUSE, LASER BELL, CYBER ARP, NOISE WASH
 * Enforces >=260 Hz stereo HPF and key-scaled FM index to prevent high-register aliasing.
 * Zero samples, zero per-sample float divisions. */
#include "mna/voices.h"
#include <math.h>
#include <string.h>

void mna_rave_hi_init(mna_rave_hi_t *h, float sr)
{
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->sr = (sr > 8000.0f) ? sr : 44118.0f;
    h->rng = 0x9204A51Du;
    for (uint32_t k = 0u; k < MNA_RAVE_POLY; ++k) {
        mna_adsr_init(&h->v[k].amp_env);
        mna_adsr_init(&h->v[k].flt_env);
        mna_svf_init(&h->v[k].flt);
        h->v[k].cur_hz = 523.25f;
        h->v[k].target_hz = 523.25f;
    }
    mna_onepole_init(&h->hpf_l);
    mna_onepole_init(&h->hpf_r);
    mna_onepole_set(&h->hpf_l, 270.0f, h->sr);
    mna_onepole_set(&h->hpf_r, 270.0f, h->sr);
}

void mna_rave_hi_note_on(mna_rave_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mna_track_cfg_t *cfg)
{
    if (!h || !cfg || midi_note == 0u) return;
    while (midi_note < 60u) midi_note = (uint8_t)(midi_note + 12u);
    while (midi_note > 92u) midi_note = (uint8_t)(midi_note - 12u);

    uint8_t raw_p = cfg->preset % MNA_NUM_PRESETS;
    uint8_t pr = raw_p % 6u;
    uint8_t bank = raw_p / 6u;
    float dec_n = (float)cfg->p[2] * 0.01f;
    if (bank == 1u) dec_n = mna_clampf(dec_n + 0.16f, 0.0f, 1.0f);
    else if (bank == 2u) dec_n = mna_clampf(dec_n - 0.12f, 0.0f, 1.0f);

    /* 2-voice allocation (CYBER ARP prefers crisp mono-legato on slides) */
    uint32_t slot = 0u;
    if (!(pr == MNA_RAVE_CYBER_ARP && slide)) {
        if (!h->v[0].active || h->v[0].amp_env.stage == 0u) slot = 0u;
        else if (!h->v[1].active || h->v[1].amp_env.stage == 0u) slot = 1u;
        else slot = (h->v[0].age <= h->v[1].age) ? 0u : 1u;
    }

    mna_rave_voice_t *v = &h->v[slot];
    float hz = mna_midi_to_hz((float)midi_note);
    bool legato = slide && v->active && v->amp_env.stage != 0u;

    v->active    = 1u;
    v->gate      = 1u;
    v->note      = midi_note;
    v->age       = ++h->age_ctr;
    v->target_hz = hz;
    if (!legato) v->cur_hz = hz;
    v->vel       = mna_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);

    float atk = 0.004f, dec = 0.25f, sus = 0.25f, rel = 0.20f;
    switch (pr) {
    case MNA_RAVE_STAB:        atk = 0.002f; dec = 0.12f + 0.30f * dec_n; sus = 0.08f; rel = 0.08f + 0.18f * dec_n; break;
    case MNA_RAVE_DETROIT_PAD: atk = 0.09f + 0.22f * dec_n; dec = 0.70f; sus = 0.68f; rel = 0.45f + 0.65f * dec_n; break;
    case MNA_RAVE_WAREHOUSE:   atk = 0.003f; dec = 0.18f + 0.36f * dec_n; sus = 0.16f; rel = 0.10f + 0.22f * dec_n; break;
    case MNA_RAVE_LASER_BELL:  atk = 0.001f; dec = 0.25f + 0.90f * dec_n; sus = 0.0f;  rel = 0.22f + 0.48f * dec_n; break;
    case MNA_RAVE_CYBER_ARP:   atk = 0.002f; dec = 0.09f + 0.26f * dec_n; sus = 0.05f; rel = 0.07f + 0.16f * dec_n; break;
    default: /* NOISE WASH */  atk = 0.12f + 0.20f * dec_n; dec = 0.65f; sus = 0.55f; rel = 0.38f + 0.62f * dec_n; break;
    }
    mna_adsr_set(&v->amp_env, atk, dec, sus, rel, h->sr);
    mna_adsr_set(&v->flt_env, atk, dec * 0.70f, 0.18f, rel, h->sr);
    if (!legato) {
        mna_adsr_gate(&v->amp_env, true);
        mna_adsr_gate(&v->flt_env, true);
    }
}

void mna_rave_hi_all_notes_off(mna_rave_hi_t *h)
{
    if (!h) return;
    for (uint32_t k = 0u; k < MNA_RAVE_POLY; ++k) {
        h->v[k].gate = 0u;
        mna_adsr_gate(&h->v[k].amp_env, false);
        mna_adsr_gate(&h->v[k].flt_env, false);
    }
}

void mna_rave_hi_process(mna_rave_hi_t *h, const mna_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!h || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MNA_RAVE_POLY; ++k) {
        if (h->v[k].active && h->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else h->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t raw_p = cfg->preset % MNA_NUM_PRESETS;
    uint8_t pr   = raw_p % 6u;
    uint8_t bank = raw_p / 6u;
    float cut_n  = (float)cfg->p[0] * 0.01f;
    float glid_n = (float)cfg->p[1] * 0.01f;
    float air_n  = (float)cfg->p[3] * 0.01f;
    if (bank == 1u) cut_n = mna_clampf(cut_n * 0.86f, 0.08f, 1.0f);
    else if (bank == 2u) air_n = mna_clampf(air_n + 0.18f, 0.0f, 1.0f);
    float inv_sr = 1.0f / h->sr;

    float base_fc   = 650.0f + cut_n * cut_n * 9200.0f;
    float glide_s   = 0.008f + 0.140f * glid_n;
    float glide_c   = 1.0f - expf(-1.0f / (glide_s * h->sr));
    float vib_inc   = 5.4f * inv_sr;
    float vib_depth = (pr == MNA_RAVE_DETROIT_PAD || pr == MNA_RAVE_NOISE_WASH) ? (0.004f + 0.012f * glid_n) : (0.003f * glid_n);

    for (uint32_t k = 0u; k < MNA_RAVE_POLY; ++k) {
        if (any & (1u << k)) {
            float fc = base_fc * (0.65f + 1.15f * h->v[k].flt_env.val);
            float res = (pr == MNA_RAVE_NOISE_WASH) ? (0.58f + 0.24f * air_n)
                      : ((pr == MNA_RAVE_STAB || pr == MNA_RAVE_WAREHOUSE) ? 0.34f : 0.20f);
            mna_svf_set_res(&h->v[k].flt, fc, res, h->sr);
        }
    }

    for (uint32_t i = 0u; i < frames; ++i) {
        float vib = mna_fast_sin_phase(h->vib_ph);
        h->vib_ph += vib_inc;
        if (h->vib_ph >= 1.0f) h->vib_ph -= 1.0f;
        float noise = mna_rng_bipolar(&h->rng);

        float acc_l = 0.0f, acc_r = 0.0f;
        for (uint32_t k = 0u; k < MNA_RAVE_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mna_rave_voice_t *v = &h->v[k];
            float amp  = mna_adsr_tick(&v->amp_env);
            float fenv = mna_adsr_tick(&v->flt_env);

            v->cur_hz += (v->target_hz - v->cur_hz) * glide_c;
            float dt = mna_clampf(v->cur_hz * (1.0f + vib_depth * vib) * inv_sr, 0.001f, 0.36f);
            float s = 0.0f;

            switch (pr) {
            case MNA_RAVE_STAB: {
                /* 90s Rave minor-triad chord stab (root + m3 1.1892 + 5th 1.4983!) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.1892f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * 1.4983f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                s = 0.38f * (2.0f * v->ph1 - 1.0f)
                  + 0.34f * (2.0f * v->ph2 - 1.0f)
                  + 0.30f * (2.0f * v->ph3 - 1.0f)
                  + noise * (0.04f + 0.08f * air_n) * fenv;
                break;
            }
            case MNA_RAVE_DETROIT_PAD: {
                /* Lush Detroit minor-7th detuned pad */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * (1.007f + 0.005f * air_n); if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * 1.4983f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                float saw = 0.45f * (2.0f * v->ph1 - 1.0f) + 0.35f * (2.0f * v->ph2 - 1.0f);
                float fifth = mna_fast_sin_phase(v->ph3) * 0.32f;
                s = saw + fifth;
                break;
            }
            case MNA_RAVE_WAREHOUSE: {
                /* Classic Warehouse Organ/Brass fifth-stack chord */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.4983f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * 2.004f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                float p1 = (v->ph1 < 0.35f) ? 0.7f : -0.7f;
                float p2 = (v->ph2 < 0.42f) ? 0.6f : -0.6f;
                s = 0.45f * p1 + 0.35f * p2 + 0.25f * mna_fast_sin_phase(v->ph3);
                break;
            }
            case MNA_RAVE_LASER_BELL: {
                /* Sci-fi FM Laser Bell (1:3.51 ratio, key-scaled anti-alias) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 3.51f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mna_clampf(1.0f - dt * 6.0f, 0.12f, 1.0f);
                float idx = (0.28f + 0.65f * air_n) * fenv * ks;
                float pm = v->ph1 + idx * mna_fast_sin_phase(v->mod_ph);
                pm -= (float)(int)pm;
                if (pm < 0.0f) pm += 1.0f;
                s = mna_fast_sin_phase(pm);
                break;
            }
            case MNA_RAVE_CYBER_ARP: {
                /* Crisp neon pulse + saw cyberpunk arp */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float pw = 0.24f + 0.22f * air_n;
                float pls = (v->ph1 < pw) ? 0.85f : -0.85f;
                s = 0.65f * pls + 0.35f * (2.0f * v->ph2 - 1.0f);
                break;
            }
            default: { /* MNA_RAVE_NOISE_WASH */
                v->ph1 += dt * 0.5f; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                s = noise * (0.55f + 0.35f * air_n) + mna_fast_sin_phase(v->ph1) * 0.25f;
                break;
            }
            }

            float lp, bp;
            mna_svf_tick(&v->flt, s, &lp, &bp, NULL);
            float filt = (pr == MNA_RAVE_NOISE_WASH) ? (bp * 0.85f + lp * 0.25f) : lp;
            float vsig = filt * amp * v->vel * 0.40f;
            acc_l += vsig * (k == 0u ? 0.86f : 1.14f);
            acc_r += vsig * (k == 0u ? 1.14f : 0.86f);
        }

        out_l[i] = mna_sanitize(mna_onepole_hp(&h->hpf_l, acc_l));
        out_r[i] = mna_sanitize(mna_onepole_hp(&h->hpf_r, acc_r));
    }
}
