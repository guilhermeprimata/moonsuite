/* MOONLOFI Track 3 (3-Voice Cozy Jazz Chords / Keys, HPF >=145 Hz + Wow/Flutter)
 *        & Track 4 (2-Voice Melodic Lo-Fi Lead / Texture, HPF >=260 Hz)
 * Track 3 Presets: DUSTY TINE, CASSETTE EP, WARM FELT, TAPE ORGAN, VHS PAD, JAZZ GUITAR
 * Track 4 Presets: TAPE FLUTE, MUSIC BOX, DREAM BELL, SOFT WHISTL, VINYL PLUCK, CLOUD PAD
 * Zero per-sample divisions, key-scaled FM to prevent high-register aliasing. */
#include "mlf/voices.h"
#include <string.h>

/* ==================== TRACK 3: CHORDS / KEYS (3-VOICE COZY JAZZ) ==================== */

void mlf_chord_init(mlf_chord_t *m, float sr)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sr = (sr > 8000.0f) ? sr : 44118.0f;
    for (uint32_t k = 0u; k < MLF_CHORD_POLY; ++k) {
        mlf_adsr_init(&m->v[k].amp_env);
        mlf_adsr_init(&m->v[k].flt_env);
        mlf_svf_reset(&m->v[k].flt);
    }
    mlf_onepole_reset(&m->hpf_l);
    mlf_onepole_reset(&m->hpf_r);
    mlf_onepole_set_hp(&m->hpf_l, 150.0f, m->sr);
    mlf_onepole_set_hp(&m->hpf_r, 150.0f, m->sr);
}

static void chord_trigger_single(mlf_chord_t *m, uint8_t note, uint8_t vel, const mlf_track_cfg_t *cfg)
{
    while (note < 48u) note = (uint8_t)(note + 12u);
    while (note > 76u) note = (uint8_t)(note - 12u);

    uint32_t slot = 0u;
    uint32_t oldest = 0xFFFFFFFFu;
    for (uint32_t k = 0u; k < MLF_CHORD_POLY; ++k) {
        if (!m->v[k].active || m->v[k].amp_env.stage == 0u) {
            slot = k;
            break;
        }
        if (m->v[k].age < oldest) {
            oldest = m->v[k].age;
            slot = k;
        }
    }

    mlf_chord_voice_t *v = &m->v[slot];
    uint8_t pr = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float env_n = (float)cfg->p[2] * 0.01f;

    v->active = 1u;
    v->gate = 1u;
    v->note = note;
    v->age = ++m->age_ctr;
    v->hz = mlf_midi_to_hz((float)note);
    v->vel = mlf_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);
    v->tine_env = 1.0f;

    float atk = 0.008f, dec = 0.55f, sus = 0.35f, rel = 0.28f;
    switch (pr) {
    case MLF_CHORD_DUSTY_TINE:  atk = 0.005f; dec = 0.45f + 0.90f * env_n; sus = 0.24f; rel = 0.22f + 0.32f * env_n; break;
    case MLF_CHORD_CASSETTE_EP: atk = 0.004f; dec = 0.50f + 0.95f * env_n; sus = 0.22f; rel = 0.26f + 0.34f * env_n; break;
    case MLF_CHORD_WARM_FELT:   atk = 0.010f; dec = 0.42f + 0.85f * env_n; sus = 0.16f; rel = 0.25f + 0.38f * env_n; break;
    case MLF_CHORD_TAPE_ORGAN:  atk = 0.012f; dec = 0.30f;                 sus = 0.72f; rel = 0.12f + 0.18f * env_n; break;
    case MLF_CHORD_VHS_PAD:     atk = 0.080f + 0.20f * env_n; dec = 0.65f; sus = 0.68f; rel = 0.40f + 0.55f * env_n; break;
    default:                    atk = 0.004f; dec = 0.26f + 0.55f * env_n; sus = 0.10f; rel = 0.18f + 0.22f * env_n; break; /* JAZZ GUITAR */
    }
    mlf_adsr_set(&v->amp_env, atk, dec, sus, rel, m->sr);
    mlf_adsr_set(&v->flt_env, atk, dec * 0.70f, 0.22f, rel, m->sr);
    mlf_adsr_gate(&v->amp_env, true);
    mlf_adsr_gate(&v->flt_env, true);
}

void mlf_chord_note_on(mlf_chord_t *m, uint8_t root_note, uint8_t vel, mlf_chord_voicing_t voicing, const mlf_track_cfg_t *cfg)
{
    if (!m || !cfg || root_note == 0u) return;

    /* Bill Evans Rootless Type A/B, Maj9, Min9, Dom9, Quartal, Sus2 */
    int8_t iv[3] = { 0, 0, 0 };
    uint8_t count = 1u;
    switch (voicing) {
    case MLF_VOIC_SINGLE:  count = 1u; iv[0] = 0; break;
    case MLF_VOIC_MIN9_A:  count = 3u; iv[0] = 3;  iv[1] = 10; iv[2] = 14; break; /* b3, b7, 9 */
    case MLF_VOIC_MIN9_B:  count = 3u; iv[0] = -2; iv[1] = 2;  iv[2] = 3;  break; /* b7, 9, b3 */
    case MLF_VOIC_MAJ9_A:  count = 3u; iv[0] = 4;  iv[1] = 11; iv[2] = 14; break; /* 3, 7, 9 */
    case MLF_VOIC_MAJ9_B:  count = 3u; iv[0] = -1; iv[1] = 2;  iv[2] = 4;  break; /* 7, 9, 3 */
    case MLF_VOIC_DOM9:    count = 3u; iv[0] = 4;  iv[1] = 10; iv[2] = 14; break; /* 3, b7, 9 */
    case MLF_VOIC_QUARTAL: count = 3u; iv[0] = 0;  iv[1] = 5;  iv[2] = 10; break; /* 1, 4, b7 */
    default:               count = 3u; iv[0] = 0;  iv[1] = 2;  iv[2] = 7;  break; /* Sus2 */
    }
    for (uint8_t i = 0u; i < count; ++i) {
        int n = (int)root_note + (int)iv[i];
        if (n < 48) n += 12;
        if (n > 74) n -= 12;
        chord_trigger_single(m, (uint8_t)n, vel, cfg);
    }
}

void mlf_chord_all_notes_off(mlf_chord_t *m)
{
    if (!m) return;
    for (uint32_t k = 0u; k < MLF_CHORD_POLY; ++k) {
        m->v[k].gate = 0u;
        mlf_adsr_gate(&m->v[k].amp_env, false);
        mlf_adsr_gate(&m->v[k].flt_env, false);
    }
}

void mlf_chord_process(mlf_chord_t *m, const mlf_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!m || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MLF_CHORD_POLY; ++k) {
        if (m->v[k].active && m->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else m->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t pr = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float cut_n  = (float)cfg->p[0] * 0.01f;
    float wow_n  = (float)cfg->p[1] * 0.01f;
    float trem_n = (float)cfg->p[3] * 0.01f;
    float inv_sr = 1.0f / m->sr;

    /* Warm, velvety lo-fi filter range */
    float base_fc  = 340.0f + cut_n * cut_n * 3800.0f;
    float wow_inc  = 0.85f * inv_sr;
    float trem_inc = ((pr == MLF_CHORD_TAPE_ORGAN) ? 4.2f : 3.4f) * inv_sr;
    float tine_mul = expf(-4.6f * inv_sr / 0.065f);
    float wow_depth = 0.0012f + 0.0095f * wow_n; /* Gentle cozy cassette pitch drift */

    float dt_v[MLF_CHORD_POLY];
    for (uint32_t k = 0u; k < MLF_CHORD_POLY; ++k) {
        if (any & (1u << k)) {
            dt_v[k] = mlf_clampf(m->v[k].hz * inv_sr, 0.0005f, 0.30f);
            float fenv = m->v[k].flt_env.val;
            float fc = base_fc * (0.85f + 1.25f * fenv);
            mlf_svf_set(&m->v[k].flt, fc, 0.14f, m->sr);
        } else {
            dt_v[k] = 0.0f;
        }
    }

    static const float k_pan_l[MLF_CHORD_POLY] = { 0.84f, 1.00f, 1.16f };
    static const float k_pan_r[MLF_CHORD_POLY] = { 1.16f, 1.00f, 0.84f };

    for (uint32_t i = 0u; i < frames; ++i) {
        float wow = mlf_sin_phase(m->wow_ph);
        m->wow_ph += wow_inc;
        if (m->wow_ph >= 1.0f) m->wow_ph -= 1.0f;

        float trem = mlf_sin_phase(m->trem_ph);
        m->trem_ph += trem_inc;
        if (m->trem_ph >= 1.0f) m->trem_ph -= 1.0f;

        float pitch_mul = 1.0f + wow_depth * wow;
        float acc_l = 0.0f;
        float acc_r = 0.0f;

        for (uint32_t k = 0u; k < MLF_CHORD_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mlf_chord_voice_t *v = &m->v[k];
            float amp = mlf_adsr_process(&v->amp_env);
            (void)mlf_adsr_process(&v->flt_env);
            float dt = dt_v[k] * pitch_mul;
            float s = 0.0f;

            switch (pr) {
            case MLF_CHORD_DUSTY_TINE: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.0018f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->mod_ph += dt * 6.27f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float body = 0.66f * mlf_sin_phase(v->ph1) + 0.34f * mlf_sin_phase(v->ph2);
                float tine = mlf_sin_phase(v->mod_ph) * v->tine_env * 0.28f * v->vel;
                s = mlf_soft_clip((body + tine) * 1.18f);
                v->tine_env *= tine_mul;
                break;
            }
            case MLF_CHORD_CASSETTE_EP: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 11.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mlf_clampf(1.0f - dt * 12.0f, 0.14f, 1.0f);
                float idx = (0.16f + 0.30f * wow_n) * v->tine_env * ks;
                float pm = v->ph1 + idx * mlf_sin_phase(v->mod_ph);
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mlf_sin_phase(pm);
                v->tine_env *= tine_mul;
                break;
            }
            case MLF_CHORD_WARM_FELT: {
                /* Cozy damped upright felt piano: warm fundamental + soft 2nd & 3rd partials */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.001f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float tri = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                s = 0.62f * mlf_sin_phase(v->ph1) + 0.24f * tri + 0.16f * mlf_sin_phase(v->ph2) * (0.4f + 0.6f * v->tine_env);
                v->tine_env *= tine_mul;
                break;
            }
            case MLF_CHORD_TAPE_ORGAN: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * 3.0f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                s = 0.56f * mlf_sin_phase(v->ph1) + 0.28f * mlf_sin_phase(v->ph2) + 0.16f * mlf_sin_phase(v->ph3);
                break;
            }
            case MLF_CHORD_VHS_PAD: {
                float det = 0.005f + 0.007f * wow_n;
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * (1.0f + det); if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * (1.0f - det); if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                float t1 = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                s = 0.44f * t1 + 0.28f * (2.0f * v->ph2 - 1.0f) + 0.28f * (2.0f * v->ph3 - 1.0f);
                break;
            }
            default: { /* MLF_CHORD_JAZZ_GUITAR */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float tri = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                float saw = 2.0f * v->ph1 - 1.0f;
                s = (0.58f * tri + 0.26f * saw + 0.16f * mlf_sin_phase(v->ph2)) * (0.65f + 0.35f * v->tine_env);
                v->tine_env *= tine_mul;
                break;
            }
            }

            float lp;
            mlf_svf_step(&v->flt, s, &lp, NULL, NULL);
            float vsig = lp * amp * v->vel * 0.42f;
            acc_l += vsig * k_pan_l[k];
            acc_r += vsig * k_pan_r[k];
        }

        /* Warm stereo auto-pan / tremolo driven by K4:TREM */
        float depth = trem_n * 0.46f;
        float trem_l = 1.0f - depth * (0.5f + 0.5f * trem);
        float trem_r = 1.0f - depth * (0.5f - 0.5f * trem);

        out_l[i] = mlf_sanitize(mlf_onepole_hp(&m->hpf_l, acc_l * trem_l));
        out_r[i] = mlf_sanitize(mlf_onepole_hp(&m->hpf_r, acc_r * trem_r));
    }
}

/* ==================== TRACK 4: LEAD / TEXTURE (2-VOICE LO-FI HOOKS & AIR) ==================== */

void mlf_lead_init(mlf_lead_t *h, float sr)
{
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->sr = (sr > 8000.0f) ? sr : 44118.0f;
    h->rng = 0x73B210F1u;
    for (uint32_t k = 0u; k < MLF_LEAD_POLY; ++k) {
        mlf_adsr_init(&h->v[k].amp_env);
        mlf_adsr_init(&h->v[k].flt_env);
        mlf_svf_reset(&h->v[k].flt);
        h->v[k].cur_hz = 660.0f;
        h->v[k].target_hz = 660.0f;
    }
    mlf_onepole_reset(&h->air_lp);
    mlf_onepole_set_lp(&h->air_lp, 2600.0f, h->sr);
    mlf_onepole_reset(&h->hpf_l);
    mlf_onepole_reset(&h->hpf_r);
    mlf_onepole_set_hp(&h->hpf_l, 275.0f, h->sr);
    mlf_onepole_set_hp(&h->hpf_r, 275.0f, h->sr);
}

void mlf_lead_note_on(mlf_lead_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mlf_track_cfg_t *cfg)
{
    if (!h || !cfg || midi_note == 0u) return;
    while (midi_note < 67u) midi_note = (uint8_t)(midi_note + 12u);
    while (midi_note > 91u) midi_note = (uint8_t)(midi_note - 12u);

    uint8_t pr = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float dec_n = (float)cfg->p[2] * 0.01f;

    uint32_t slot = 0u;
    if (pr != MLF_LEAD_SOFT_WHISTL) {
        if (!h->v[0].active || h->v[0].amp_env.stage == 0u) slot = 0u;
        else if (!h->v[1].active || h->v[1].amp_env.stage == 0u) slot = 1u;
        else slot = (h->v[0].age <= h->v[1].age) ? 0u : 1u;
    }

    mlf_lead_voice_t *v = &h->v[slot];
    float hz = mlf_midi_to_hz((float)midi_note);
    bool legato = (pr == MLF_LEAD_SOFT_WHISTL && v->active && v->amp_env.stage != 0u) || slide;

    v->active = 1u;
    v->gate = 1u;
    v->note = midi_note;
    v->age = ++h->age_ctr;
    v->target_hz = hz;
    if (!legato) v->cur_hz = hz;
    v->vel = mlf_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);

    float atk = 0.008f, dec = 0.35f, sus = 0.30f, rel = 0.25f;
    switch (pr) {
    case MLF_LEAD_TAPE_FLUTE:  atk = 0.042f; dec = 0.32f; sus = 0.70f; rel = 0.20f + 0.28f * dec_n; break;
    case MLF_LEAD_MUSIC_BOX:   atk = 0.002f; dec = 0.24f + 0.85f * dec_n; sus = 0.0f; rel = 0.22f + 0.45f * dec_n; break;
    case MLF_LEAD_DREAM_BELL:  atk = 0.004f; dec = 0.38f + 1.05f * dec_n; sus = 0.05f; rel = 0.30f + 0.55f * dec_n; break;
    case MLF_LEAD_SOFT_WHISTL: atk = 0.018f; dec = 0.22f; sus = 0.80f; rel = 0.14f + 0.22f * dec_n; break;
    case MLF_LEAD_VINYL_PLUCK: atk = 0.002f; dec = 0.14f + 0.38f * dec_n; sus = 0.0f; rel = 0.12f + 0.22f * dec_n; break;
    default:                   atk = 0.16f + 0.32f * dec_n; dec = 0.75f; sus = 0.65f; rel = 0.55f + 0.70f * dec_n; break; /* CLOUD PAD */
    }
    mlf_adsr_set(&v->amp_env, atk, dec, sus, rel, h->sr);
    mlf_adsr_set(&v->flt_env, atk, dec * 0.75f, 0.22f, rel, h->sr);
    if (!legato) {
        mlf_adsr_gate(&v->amp_env, true);
        mlf_adsr_gate(&v->flt_env, true);
    }
}

void mlf_lead_all_notes_off(mlf_lead_t *h)
{
    if (!h) return;
    for (uint32_t k = 0u; k < MLF_LEAD_POLY; ++k) {
        h->v[k].gate = 0u;
        mlf_adsr_gate(&h->v[k].amp_env, false);
        mlf_adsr_gate(&h->v[k].flt_env, false);
    }
}

void mlf_lead_process(mlf_lead_t *h, const mlf_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!h || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MLF_LEAD_POLY; ++k) {
        if (h->v[k].active && h->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else h->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t pr = ((cfg->preset % MLF_NUM_PRESETS) % 6u);
    float cut_n = (float)cfg->p[0] * 0.01f;
    float vib_n = (float)cfg->p[1] * 0.01f;
    float air_n = (float)cfg->p[3] * 0.01f;
    float inv_sr = 1.0f / h->sr;

    float base_fc = 720.0f + cut_n * cut_n * 7600.0f;
    float glide_s = (pr == MLF_LEAD_SOFT_WHISTL) ? (0.025f + 0.14f * vib_n) : (0.008f + 0.045f * vib_n);
    float glide_c = 1.0f - expf(-1.0f / (glide_s * h->sr));
    float vib_inc = ((pr == MLF_LEAD_TAPE_FLUTE) ? 4.8f : 5.2f) * inv_sr;
    float vib_depth = 0.002f + 0.015f * vib_n;

    for (uint32_t k = 0u; k < MLF_LEAD_POLY; ++k) {
        if (any & (1u << k)) {
            float fc = base_fc * (0.72f + 0.72f * h->v[k].flt_env.val);
            mlf_svf_set(&h->v[k].flt, fc, 0.16f, h->sr);
        }
    }

    for (uint32_t i = 0u; i < frames; ++i) {
        float vib = mlf_sin_phase(h->vib_ph);
        h->vib_ph += vib_inc;
        if (h->vib_ph >= 1.0f) h->vib_ph -= 1.0f;
        float air_noise = mlf_onepole_lp(&h->air_lp, mlf_rng_bipolar(&h->rng));

        float acc_l = 0.0f, acc_r = 0.0f;
        for (uint32_t k = 0u; k < MLF_LEAD_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mlf_lead_voice_t *v = &h->v[k];
            float amp = mlf_adsr_process(&v->amp_env);
            float fenv = mlf_adsr_process(&v->flt_env);

            v->cur_hz += (v->target_hz - v->cur_hz) * glide_c;
            float dt = mlf_clampf(v->cur_hz * (1.0f + vib_depth * vib) * inv_sr, 0.001f, 0.34f);
            float s = 0.0f;

            switch (pr) {
            case MLF_LEAD_TAPE_FLUTE: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                s = 0.72f * mlf_sin_phase(v->ph1) + 0.18f * mlf_sin_phase(v->ph2) + air_noise * (0.08f + 0.22f * air_n);
                break;
            }
            case MLF_LEAD_MUSIC_BOX: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 4.01f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mlf_clampf(1.0f - dt * 6.0f, 0.14f, 1.0f);
                float idx = (0.18f + 0.42f * air_n) * fenv * ks;
                float pm = v->ph1 + idx * mlf_sin_phase(v->mod_ph);
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mlf_sin_phase(pm);
                break;
            }
            case MLF_LEAD_DREAM_BELL: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 3.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mlf_clampf(1.0f - dt * 5.0f, 0.14f, 1.0f);
                float idx = (0.14f + 0.36f * air_n) * fenv * ks;
                float pm = v->ph1 + idx * mlf_sin_phase(v->mod_ph);
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = 0.76f * mlf_sin_phase(pm) + 0.24f * mlf_sin_phase(v->ph1);
                break;
            }
            case MLF_LEAD_SOFT_WHISTL: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                float tri = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                s = mlf_sin_phase(v->ph1) * 0.65f + tri * 0.25f + air_noise * (0.04f + 0.14f * air_n);
                break;
            }
            case MLF_LEAD_VINYL_PLUCK: {
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 2.01f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mlf_clampf(1.0f - dt * 5.0f, 0.15f, 1.0f);
                float idx = (0.16f + 0.38f * air_n) * fenv * ks;
                float pm = v->ph1 + idx * mlf_sin_phase(v->mod_ph);
                pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mlf_sin_phase(pm);
                break;
            }
            default: { /* MLF_LEAD_CLOUD_PAD: lush lo-fi pad + cozy rainy air */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.006f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float t1 = 4.0f * (v->ph1 < 0.5f ? v->ph1 : (1.0f - v->ph1)) - 1.0f;
                float t2 = 4.0f * (v->ph2 < 0.5f ? v->ph2 : (1.0f - v->ph2)) - 1.0f;
                s = 0.42f * t1 + 0.36f * t2 + air_noise * (0.10f + 0.28f * air_n);
                break;
            }
            }

            float lp;
            mlf_svf_step(&v->flt, s, &lp, NULL, NULL);
            float vsig = lp * amp * v->vel * 0.38f;
            acc_l += vsig * (k == 0u ? 0.88f : 1.12f);
            acc_r += vsig * (k == 0u ? 1.12f : 0.88f);
        }

        out_l[i] = mlf_sanitize(mlf_onepole_hp(&h->hpf_l, acc_l));
        out_r[i] = mlf_sanitize(mlf_onepole_hp(&h->hpf_r, acc_r));
    }
}
