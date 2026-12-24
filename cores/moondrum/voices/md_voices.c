/* MoonDrum 11-voice 100% synthesized drum engine (808 / 909 / HYBRID + Alt voices)
 * Native rate: 24,000,000 / 544 Hz (44,117.647 Hz), zero samples, zero trig/pow in hot loop. */
#include "md/engine.h"

/* Precomputed 2^(st/12) table for tune -24..+24 semitones (index = tune + 24) */
static const float k_semi_ratio[49] = {
    0.250000f, 0.264866f, 0.280616f, 0.297302f, 0.314980f, 0.333710f, 0.353553f, 0.374577f,
    0.396850f, 0.420448f, 0.445449f, 0.471937f, 0.500000f, 0.529732f, 0.561231f, 0.594604f,
    0.629961f, 0.667420f, 0.707107f, 0.749154f, 0.793701f, 0.840896f, 0.890899f, 0.943874f,
    1.000000f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f,
    1.587401f, 1.681793f, 1.781797f, 1.887749f, 2.000000f, 2.118926f, 2.244924f, 2.378414f,
    2.519842f, 2.669680f, 2.828427f, 2.996614f, 3.174802f, 3.363586f, 3.563595f, 3.775497f,
    4.000000f
};

static inline float md_osc(float *p, float hz)
{
    float x = *p + hz * MD_RATE_INV;
    if (x >= 1.0f) {
        x -= 1.0f;
        if (x >= 1.0f) x -= 1.0f;
    }
    *p = x;
    float y = x + x - 1.0f;
    float ay = (y < 0.0f) ? -y : y;
    float s = 4.0f * y * (ay - 1.0f);
    float as = (s < 0.0f) ? -s : s;
    return s * (0.775f + 0.225f * as);
}

static inline float md_sq(float *p, float hz)
{
    float x = *p + hz * MD_RATE_INV;
    if (x >= 1.0f) {
        x -= 1.0f;
        if (x >= 1.0f) x -= 1.0f;
    }
    *p = x;
    return (x < 0.5f) ? 1.0f : -1.0f;
}

static inline float md_rnd(md_engine_t *eng)
{
    uint32_t x = eng->noise_rng ? eng->noise_rng : 765421u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    eng->noise_rng = x;
    return (float)(x >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

static float compute_tail(uint8_t trk, uint8_t decay_0_100, uint8_t character, bool alt)
{
    static const float k_min_t[MD_NUM_TRACKS] = {
        0.99940f, 0.99880f, 0.99920f, 0.99910f, 0.99890f,
        0.99700f, 0.99880f, 0.99650f, 0.99920f, 0.99950f, 0.99850f
    };
    static const float k_max_t[MD_NUM_TRACKS] = {
        0.99992f, 0.99972f, 0.99984f, 0.99978f, 0.99972f,
        0.99900f, 0.99976f, 0.99910f, 0.99988f, 0.99995f, 0.99970f
    };
    float d = md_clampf((float)decay_0_100 * 0.01f, 0.0f, 1.0f);
    if (character == MD_CHAR_909 && trk == MD_TRK_BD) d *= 0.80f;
    if (alt && trk == MD_TRK_CP) d *= 0.55f; /* Maracas shorter than clap */
    if (alt && trk == MD_TRK_CB) {
        /* Dedicated Crash Cymbal: lush long shimmering decay */
        return 0.99935f + (0.99993f - 0.99935f) * d;
    }
    return k_min_t[trk] + (k_max_t[trk] - k_min_t[trk]) * d;
}

static void voice_fire_now(md_engine_t *eng, uint8_t trk, uint8_t vel, uint8_t flags)
{
    if (trk >= MD_NUM_TRACKS || vel == 0u) return;
    /* Musical mutual OH/CH choke (~7 ms smooth decay, zero click) */
    if (trk == MD_TRK_CH || trk == MD_TRK_OH) {
        uint8_t other = (trk == MD_TRK_CH) ? MD_TRK_OH : MD_TRK_CH;
        if (eng->voices[other].env > 0.0001f) {
            eng->voices[other].tail = 0.985f;
        }
    }

    const md_voice_params_t *vp = &eng->project.voices[trk];
    md_voice_state_t *v = &eng->voices[trk];

    /* Click-free retrigger: crossfade from previous sample over 48 samples (~1.1 ms) */
    if (v->env > 0.001f) {
        v->declick_src = v->last_out;
        v->declick_cnt = 48u;
    } else {
        v->declick_src = 0.0f;
        v->declick_cnt = 0u;
    }

    float vel_norm = (float)(vel > 127u ? 127u : vel) * (1.0f / 127.0f);
    if (flags & MD_STEP_ACCENT) {
        float acc_boost = 1.0f + (float)eng->project.fx.accent_level * 0.0045f;
        vel_norm = md_clampf(vel_norm * acc_boost, 0.0f, 1.38f);
    }

    v->env = 1.0f;
    v->strength = vel_norm;
    v->age = 0u;
    v->bend = 1.0f;
    v->tail = compute_tail(trk, vp->decay, vp->character, vp->alt_voice != 0u);
    v->accented = (flags & MD_STEP_ACCENT) ? 1u : 0u;
    v->step_dly = (flags & MD_STEP_SEND_DLY) ? 1u : 0u;
    v->step_rev = (flags & MD_STEP_SEND_REV) ? 1u : 0u;
    eng->active_voice_mask |= (uint16_t)(1u << trk);
    if (trk <= MD_TRK_HT) {
        v->phase = 0.0f;
        v->phase2 = 0.0f;
    }
}

void md_voice_trigger(md_engine_t *eng, uint8_t trk, uint8_t vel, uint8_t flags)
{
    if (!eng || trk >= MD_NUM_TRACKS || vel == 0u) return;
    if (flags & MD_STEP_FLAM) {
        /* Grace hit at 62% velocity now, main hit 18 ms (~794 samples) later */
        uint8_t grace_v = (uint8_t)((vel * 62u) / 100u);
        if (grace_v < 12u) grace_v = 12u;
        voice_fire_now(eng, trk, grace_v, (uint8_t)(flags & ~MD_STEP_FLAM));
        eng->voices[trk].flam_countdown = 794u;
        eng->voices[trk].flam_vel = vel;
        eng->voices[trk].flam_flags = (uint8_t)(flags & ~MD_STEP_FLAM);
        eng->active_voice_mask |= (uint16_t)(1u << trk);
    } else {
        voice_fire_now(eng, trk, vel, flags);
    }
}

float md_voice_tick(md_engine_t *eng, uint8_t trk)
{
    md_voice_state_t *v = &eng->voices[trk];
    if (v->flam_countdown > 0u) {
        if (--v->flam_countdown == 0u) {
            voice_fire_now(eng, trk, v->flam_vel, v->flam_flags);
        }
    }
    if (v->env < 0.00015f) {
        v->env = 0.0f;
        v->last_out = 0.0f;
        if (v->flam_countdown == 0u) {
            eng->active_voice_mask &= (uint16_t)~(1u << trk);
        }
        return 0.0f;
    }

    const md_voice_params_t *vp = &eng->project.voices[trk];
    int tidx = (int)vp->tune + 24;
    if (tidx < 0) tidx = 0;
    if (tidx > 48) tidx = 48;
    const float pitch_mul = k_semi_ratio[tidx];
    const float tone_n = (float)vp->tone * 0.01f;
    const uint8_t ch = vp->character % MD_CHAR_COUNT;
    const bool alt = (vp->alt_voice != 0u);

    float e = v->env;
    float b = v->bend;
    float y = 0.0f;
    v->age++;
    v->env = md_flush_denormal(v->env * v->tail);

    switch (trk) {
    case MD_TRK_BD: {
        float bend_decay = (ch == MD_CHAR_909) ? 0.9958f : ((ch == MD_CHAR_808) ? 0.9978f : 0.9968f);
        v->bend = md_flush_denormal(v->bend * bend_decay);
        float base_hz = ((ch == MD_CHAR_909) ? 54.0f : 49.0f) * pitch_mul;
        float sweep_hz = ((ch == MD_CHAR_909) ? 165.0f : ((ch == MD_CHAR_808) ? 110.0f : 140.0f)) * pitch_mul;
        float click = (ch == MD_CHAR_808) ? (0.10f + 0.14f * tone_n) : (0.20f + 0.25f * tone_n);
        float n = md_rnd(eng);
        y = md_osc(&v->phase, base_hz + sweep_hz * b + 12.0f * e * e) + click * b * b * n;
        float drv = 1.25f + tone_n * 0.55f + (v->accented ? 0.20f : 0.0f);
        y = md_clampf(y * drv, -1.25f, 1.25f);
        y *= 1.0f - 0.15f * y * y;
        break;
    }
    case MD_TRK_SD: {
        v->bend = md_flush_denormal(v->bend * 0.9962f);
        float n = md_rnd(eng);
        float hp = n - v->prev; v->prev = n;
        v->tone += (0.35f + 0.30f * tone_n) * (n - v->tone);
        float f_body = ((ch == MD_CHAR_909) ? 195.0f : 178.0f) * pitch_mul;
        float body = md_osc(&v->phase, f_body + 75.0f * b) * e;
        float body2 = md_osc(&v->phase2, f_body * 1.62f) * e * 0.35f;
        float snappy = (0.45f + 0.65f * tone_n) * (hp * 0.65f + (n - 0.5f * v->tone) * 0.55f);
        y = ((ch == MD_CHAR_909) ? 0.52f : 0.65f) * (body + body2) + snappy;
        break;
    }
    case MD_TRK_LT:
    case MD_TRK_MT:
    case MD_TRK_HT: {
        v->bend = md_flush_denormal(v->bend * (alt ? 0.9985f : 0.9970f));
        float f0 = (trk == MD_TRK_LT) ? 94.0f : ((trk == MD_TRK_MT) ? 138.0f : 192.0f);
        if (alt) f0 *= 1.48f; /* Conga register */
        f0 *= pitch_mul;
        float sw = alt ? 0.28f : ((ch == MD_CHAR_909) ? 0.72f : 0.52f);
        y = 0.85f * md_osc(&v->phase, f0 * (1.0f + sw * b))
          + (0.18f + 0.16f * tone_n) * md_osc(&v->phase2, f0 * (alt ? 1.98f : 1.51f));
        if (ch == MD_CHAR_909) y += 0.12f * b * b * md_rnd(eng);
        break;
    }
    case MD_TRK_RS: {
        v->bend = md_flush_denormal(v->bend * 0.9945f);
        if (alt) {
            /* Claves: high resonant woody dual-sine ping */
            float fc = 2480.0f * pitch_mul;
            y = 0.72f * md_osc(&v->phase, fc) + 0.35f * md_osc(&v->phase2, fc * 1.07f);
            v->env *= 0.9975f;
        } else {
            float fr = ((ch == MD_CHAR_909) ? 510.0f : 458.0f) * pitch_mul;
            y = 0.68f * md_osc(&v->phase, fr)
              + 0.52f * md_osc(&v->phase2, fr * 3.72f)
              + (0.18f + 0.14f * tone_n) * b * md_rnd(eng);
        }
        break;
    }
    case MD_TRK_CP: {
        v->bend = md_flush_denormal(v->bend * 0.9973f);
        float n = md_rnd(eng);
        float hp = n - v->prev; v->prev = n;
        if (alt) {
            /* Maracas: bright filtered noise burst with soft attack */
            v->tone += 0.45f * (hp - v->tone);
            y = 1.25f * (hp - 0.55f * v->tone);
        } else {
            uint32_t sp = (ch == MD_CHAR_909) ? 410u : 460u;
            if (v->age == sp || v->age == sp * 2u || v->age == sp * 3u) v->env = 1.0f;
            float bp_c = (ch == MD_CHAR_909) ? 0.38f : 0.28f;
            v->tone += bp_c * (n - v->tone);
            float bp = v->tone - v->tone2;
            v->tone2 += (bp_c * 0.5f) * (v->tone - v->tone2);
            y = 1.65f * bp + (0.20f + 0.25f * tone_n) * hp;
            if (v->age < sp * 3u) v->env *= 0.994f;
        }
        break;
    }
    case MD_TRK_CH:
    case MD_TRK_OH:
    case MD_TRK_CY: {
        v->bend = md_flush_denormal(v->bend * 0.9973f);
        float n = md_rnd(eng);
        float hp = n - v->prev; v->prev = n;
        /* Inharmonic metallic oscillator bank (808 square ring + 909 bright FM grit) */
        float f1 = (trk == MD_TRK_CY ? (alt ? 3120.0f : 2740.0f) : 4190.0f) * pitch_mul;
        float f2 = (trk == MD_TRK_CY ? (alt ? 4690.0f : 3890.0f) : 5431.0f) * pitch_mul;
        float f3 = (trk == MD_TRK_CY ? 6113.0f : 7219.0f) * pitch_mul;
        float metal;
        if (ch == MD_CHAR_808) {
            metal = (md_sq(&v->phase, f1) + md_sq(&v->phase2, f2) + md_sq(&v->phase3, f3)) * 0.24f;
        } else {
            float r = md_osc(&v->phase, f1) * md_osc(&v->phase2, f2);
            metal = r * 0.65f + md_sq(&v->phase3, f3) * 0.20f;
        }
        v->tone += (0.50f + 0.28f * tone_n) * (hp - v->tone);
        float hi_noise = hp - 0.72f * v->tone;
        float m_mix = (trk == MD_TRK_CY) ? (alt ? 0.72f : 0.58f) : ((ch == MD_CHAR_909) ? 0.34f : 0.48f);
        y = (1.0f - m_mix) * hi_noise * 0.85f + m_mix * metal;
        break;
    }
    case MD_TRK_CB:
    default: {
        if (alt) {
            /* Dedicated synthesized Crash Cymbal (6-partial metallic shimmer + wide HF splash) */
            v->bend = md_flush_denormal(v->bend * 0.9982f);
            float n = md_rnd(eng);
            float hp = n - v->prev; v->prev = n;
            float f1 = 2380.0f * pitch_mul;
            float f2 = 3467.0f * pitch_mul;
            float f3 = 5281.0f * pitch_mul;
            float m1 = md_sq(&v->phase, f1) * md_osc(&v->phase2, f2);
            float m2 = md_sq(&v->phase3, f3);
            float metal = m1 * 0.58f + m2 * 0.28f;
            v->tone += (0.42f + 0.30f * tone_n) * (hp - v->tone);
            float splash = (hp - 0.55f * v->tone) * (0.85f + 0.45f * b);
            y = (ch == MD_CHAR_808)
                ? (0.48f * splash + 0.52f * metal)
                : (0.60f * splash + 0.40f * metal);
        } else {
            /* Classic 808-style dual-square Cowbell */
            v->bend = md_flush_denormal(v->bend * 0.9973f);
            float f1 = 540.0f * pitch_mul;
            float f2 = 800.0f * pitch_mul;
            float s1 = md_clampf(2.4f * md_osc(&v->phase, f1), -1.0f, 1.0f);
            float s2 = md_clampf(2.4f * md_osc(&v->phase2, f2), -1.0f, 1.0f);
            float raw = s1 * 0.54f + s2 * 0.46f;
            v->tone += (0.22f + 0.20f * tone_n) * (raw - v->tone);
            y = v->tone * 1.15f;
        }
        break;
    }
    }

    float attack = (v->age >= 18u) ? 1.0f : ((float)v->age * (1.0f / 18.0f));
    float out = e * y * attack * v->strength;
    if (v->declick_cnt > 0u) {
        float t = (float)v->declick_cnt * (1.0f / 48.0f);
        out = out * (1.0f - t) + v->declick_src * t;
        v->declick_cnt--;
    }
    v->last_out = out;
    return out;
}
