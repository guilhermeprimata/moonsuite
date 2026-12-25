/* MOONACID v2.0 — 4-Track Performance Mixer + CHOP Bus + 4 Global FX (Auto-Bypass at 0%) + Master Limiter
 * FX Chain: 1:DJ FILTER -> 2:ACID DRIVE/SAT -> 3:SYNC DELAY (2:1) -> 4:FDN REVERB (2:1) -> Master Glue + Limiter
 * Zero heap allocation, zero per-sample float divisions, strict ceiling <= 0.985, zero NaN/Inf! */
#include "mna/fx.h"
#include <string.h>

void mna_mixer_fx_init(mna_mixer_fx_t *m, float sr)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sr = (sr > 8000.0f) ? sr : 44118.0f;
    m->master_gain = 1.0f;
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        m->trk_gain[t] = 0.85f;
    }
    mna_svf_init(&m->flt_l);
    mna_svf_init(&m->flt_r);
    mna_onepole_init(&m->sat_lp_l);
    mna_onepole_init(&m->sat_lp_r);
    mna_onepole_init(&m->dly_lp_l);
    mna_onepole_init(&m->dly_lp_r);
    mna_onepole_init(&m->dly_hp_l);
    mna_onepole_init(&m->dly_hp_r);
    mna_onepole_set(&m->dly_hp_l, 220.0f, m->sr * 0.5f);
    mna_onepole_set(&m->dly_hp_r, 220.0f, m->sr * 0.5f);
    mna_chop_init(&m->chop, m->sr);
}

void mna_mixer_fx_process(mna_mixer_fx_t *m,
                          const mna_project_t *proj,
                          const float *in_l[MNA_NUM_TRACKS],
                          const float *in_r[MNA_NUM_TRACKS],
                          float kick_env,
                          float *out_lr,
                          uint32_t frames)
{
    if (!m || !proj || !out_lr || frames == 0u) return;

    /* 1. Channel gains honoring Mute & Solo */
    bool any_solo = false;
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        if (proj->tracks[t].solo) any_solo = true;
    }
    float target_g[MNA_NUM_TRACKS];
    float pan_l[MNA_NUM_TRACKS], pan_r[MNA_NUM_TRACKS];
    float cmix[MNA_NUM_TRACKS];
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        bool audible = any_solo ? (proj->tracks[t].solo != 0u) : (proj->tracks[t].mute == 0u);
        target_g[t] = audible ? ((float)proj->tracks[t].volume * 0.01f) : 0.0f;
        /* ACID A stays strict mono centered */
        float p = (t == MNA_TRK_ACID_A) ? 0.0f : mna_clampf((float)proj->tracks[t].pan * 0.02f, -1.0f, 1.0f);
        pan_l[t] = (p <= 0.0f) ? 1.0f : (1.0f - p * 0.7f);
        pan_r[t] = (p >= 0.0f) ? 1.0f : (1.0f + p * 0.7f);
        cmix[t]  = mna_clampf((float)proj->tracks[t].chop_mix * 0.01f, 0.0f, 1.0f);
    }

    /* 2. Global FX setup & real CPU auto-bypass flags at mix == 0% */
    const mna_fx_cfg_t *fx = &proj->fx;
    float flt_mix_t = (float)fx->flt_mix * 0.01f;
    float sat_mix_t = (float)fx->sat_mix * 0.01f;
    float dly_mix_t = (float)fx->dly_mix * 0.01f;
    float rev_mix_t = (float)fx->rev_mix * 0.01f;

    bool run_flt = (fx->flt_mix > 0u) || (m->flt_mix_sm > 0.002f);
    bool run_sat = (fx->sat_mix > 0u) || (m->sat_mix_sm > 0.002f);
    bool run_dly = (fx->dly_mix > 0u) || (m->dly_mix_sm > 0.002f);
    bool run_rev = (fx->rev_mix > 0u) || (m->rev_mix_sm > 0.002f);

    /* Deterministic buffer hygiene: clear stale FX tails/integrators once auto-bypassed */
    if (!run_dly && (m->dly_last_l != 0.0f || m->dly_last_r != 0.0f)) {
        memset(m->dly_buf_l, 0, sizeof(m->dly_buf_l));
        memset(m->dly_buf_r, 0, sizeof(m->dly_buf_r));
        m->dly_last_l = 0.0f;
        m->dly_last_r = 0.0f;
    }
    if (!run_rev && (m->rev_last_l != 0.0f || m->rev_last_r != 0.0f)) {
        memset(m->rev_b0, 0, sizeof(m->rev_b0));
        memset(m->rev_b1, 0, sizeof(m->rev_b1));
        memset(m->rev_b2, 0, sizeof(m->rev_b2));
        memset(m->rev_b3, 0, sizeof(m->rev_b3));
        memset(m->rev_lp, 0, sizeof(m->rev_lp));
        m->rev_last_l = 0.0f;
        m->rev_last_r = 0.0f;
    }

    bool flt_is_hp = (fx->flt_cutoff >= 54u);
    bool flt_open  = (fx->flt_cutoff >= 47u && fx->flt_cutoff <= 53u);
    if (run_flt) {
        float fc = 16000.0f;
        float res = (float)fx->flt_res * 0.0082f;
        if (flt_open) {
            fc = 17500.0f;
            res *= 0.25f;
        } else if (!flt_is_hp) {
            float n = mna_clampf((float)fx->flt_cutoff / 46.0f, 0.0f, 1.0f);
            fc = 110.0f + n * n * 13500.0f;
        } else {
            float n = mna_clampf((float)(fx->flt_cutoff - 54u) / 46.0f, 0.0f, 1.0f);
            fc = 35.0f + n * n * 5600.0f;
        }
        mna_svf_set_res(&m->flt_l, fc, res, m->sr);
        mna_svf_set_res(&m->flt_r, fc, res, m->sr);
    }
    float flt_drive = 1.0f + (float)fx->flt_tone * 0.008f;

    float sat_drive = 1.0f + (float)fx->sat_drive * 0.068f;
    uint8_t sat_mode = fx->sat_mode % 3u;
    if (run_sat) {
        float lp = 2200.0f + (float)fx->sat_color * 115.0f;
        mna_onepole_set(&m->sat_lp_l, lp, m->sr);
        mna_onepole_set(&m->sat_lp_r, lp, m->sr);
    }

    uint32_t dly_tap_l = 4096u, dly_tap_r = 4096u;
    float dly_fb = mna_clampf((float)fx->dly_fb * 0.01f, 0.0f, 0.88f);
    if (run_dly) {
        static const float k_div_beats[5] = { 0.25f, 0.50f, 0.75f, 1.00f, 0.375f };
        float beats = k_div_beats[fx->dly_div % 5u];
        float bpm = mna_clampf((float)proj->bpm, 60.0f, 180.0f);
        float d_sec = (60.0f / bpm) * beats;
        uint32_t tap = (uint32_t)(d_sec * (m->sr * 0.5f));
        if (tap < 128u) tap = 128u;
        if (tap >= MNA_DELAY_MAX_SAMPLES - 64u) tap = MNA_DELAY_MAX_SAMPLES - 64u;
        dly_tap_l = tap;
        dly_tap_r = (tap > 300u) ? (uint32_t)((tap * 3u) / 4u) : tap;
        float lp_hz = 1200.0f + (float)fx->dly_tone * 75.0f;
        mna_onepole_set(&m->dly_lp_l, lp_hz, m->sr * 0.5f);
        mna_onepole_set(&m->dly_lp_r, lp_hz, m->sr * 0.5f);
    }

    float rev_fb = 0.52f + (float)fx->rev_decay * 0.0038f;
    float rev_damp = 0.12f + (float)fx->rev_damp * 0.0068f;
    float rev_one_m_damp = 1.0f - rev_damp;

    /* Club Kick -> Acid A/B Sidechain Pump */
    float sc_amt = (float)proj->sidechain * 0.0065f;
    float sc_target = mna_clampf(kick_env * 1.15f, 0.0f, 1.0f);
    float gain_sm = 0.012f;
    float pk_decay = 0.9965f;
    float mg = mna_clampf(m->master_gain, 0.0f, 1.5f);

    float blk_pk[MNA_NUM_TRACKS] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float blk_mpk = 0.0f;

    /* Stage 1: Mix 4 tracks into per-track weighted CHOP bus + DRY bus */
    for (uint32_t i = 0u; i < frames; ++i) {
        if (sc_target > m->sc_env) m->sc_env += (sc_target - m->sc_env) * 0.06f;
        else m->sc_env += (sc_target - m->sc_env) * 0.00055f;
        float acid_duck = 1.0f - sc_amt * m->sc_env;
        if (acid_duck < 0.28f) acid_duck = 0.28f;

        float cl = 0.0f, cr = 0.0f, dl = 0.0f, dr = 0.0f;
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            m->trk_gain[t] += (target_g[t] - m->trk_gain[t]) * gain_sm;
            float g = m->trk_gain[t];
            if (t == MNA_TRK_ACID_A) g *= acid_duck;
            else if (t == MNA_TRK_ACID_B) g *= (0.5f + 0.5f * acid_duck);

            float sl   = in_l[t][i] * g * pan_l[t];
            float sr_v = in_r[t][i] * g * pan_r[t];
            float cw = cmix[t];
            float dw = 1.0f - cw;
            cl += sl * cw;
            cr += sr_v * cw;
            dl += sl * dw;
            dr += sr_v * dw;

            float a = (sl < 0.0f ? -sl : sl);
            float b = (sr_v < 0.0f ? -sr_v : sr_v);
            float p = (a > b) ? a : b;
            if (p > blk_pk[t]) blk_pk[t] = p;
        }
        m->chop_bus_l[i] = cl;
        m->chop_bus_r[i] = cr;
        m->dry_bus_l[i]  = dl;
        m->dry_bus_r[i]  = dr;
    }

    /* Stage 2: 27-Key Live CHOP Engine acts strictly on chop_bus */
    mna_chop_process(&m->chop, m->chop_bus_l, m->chop_bus_r, frames, (float)proj->bpm);

    /* Stage 3: Recombine dry_bus + chop_bus -> Global FX -> Master Glue + Limiter */
    for (uint32_t i = 0u; i < frames; ++i) {
        float sum_l = m->dry_bus_l[i] + m->chop_bus_l[i];
        float sum_r = m->dry_bus_r[i] + m->chop_bus_r[i];

        if (run_flt) {
            m->flt_mix_sm += (flt_mix_t - m->flt_mix_sm) * 0.008f;
            float lp_l, hp_l, lp_r, hp_r;
            mna_svf_tick(&m->flt_l, mna_soft_clip(sum_l * flt_drive), &lp_l, NULL, &hp_l);
            mna_svf_tick(&m->flt_r, mna_soft_clip(sum_r * flt_drive), &lp_r, NULL, &hp_r);
            float wl = flt_is_hp ? hp_l : lp_l;
            float wr = flt_is_hp ? hp_r : lp_r;
            sum_l += (wl - sum_l) * m->flt_mix_sm;
            sum_r += (wr - sum_r) * m->flt_mix_sm;
        }

        if (run_sat) {
            m->sat_mix_sm += (sat_mix_t - m->sat_mix_sm) * 0.008f;
            float wl = sum_l, wr = sum_r;
            if (sat_mode == 1u) { /* 12-bit grit */
                if (++m->sat_hold_cnt >= 2u) {
                    m->sat_hold_cnt = 0u;
                    m->sat_hold_l = mna_soft_clip(wl * sat_drive);
                    m->sat_hold_r = mna_soft_clip(wr * sat_drive);
                }
                wl = m->sat_hold_l;
                wr = m->sat_hold_r;
            } else if (sat_mode == 2u) { /* Asymmetric acid diode drive */
                wl = mna_soft_clip(wl * sat_drive + 0.16f * wl * wl);
                wr = mna_soft_clip(wr * sat_drive + 0.16f * wr * wr);
            } else { /* Warm analog tape */
                wl = mna_soft_clip(wl * sat_drive);
                wr = mna_soft_clip(wr * sat_drive);
            }
            wl = mna_onepole_lp(&m->sat_lp_l, wl);
            wr = mna_onepole_lp(&m->sat_lp_r, wr);
            sum_l += (wl - sum_l) * m->sat_mix_sm;
            sum_r += (wr - sum_r) * m->sat_mix_sm;
        }

        if (run_dly) {
            m->dly_mix_sm += (dly_mix_t - m->dly_mix_sm) * 0.008f;
            if ((m->dly_decim ^= 1u) == 0u) {
                uint32_t rl = (m->dly_w + MNA_DELAY_MAX_SAMPLES - dly_tap_l) & (MNA_DELAY_MAX_SAMPLES - 1u);
                uint32_t rr = (m->dly_w + MNA_DELAY_MAX_SAMPLES - dly_tap_r) & (MNA_DELAY_MAX_SAMPLES - 1u);
                float dl = (float)m->dly_buf_l[rl] * (1.0f / 32767.0f);
                float dr = (float)m->dly_buf_r[rr] * (1.0f / 32767.0f);
                dl = mna_onepole_hp(&m->dly_hp_l, mna_onepole_lp(&m->dly_lp_l, dl));
                dr = mna_onepole_hp(&m->dly_hp_r, mna_onepole_lp(&m->dly_lp_r, dr));
                float wl = mna_soft_clip(sum_l + dr * dly_fb);
                float wr = mna_soft_clip(sum_r + dl * dly_fb);
                m->dly_buf_l[m->dly_w] = (int16_t)(mna_clampf(wl, -1.0f, 1.0f) * 32767.0f);
                m->dly_buf_r[m->dly_w] = (int16_t)(mna_clampf(wr, -1.0f, 1.0f) * 32767.0f);
                m->dly_w = (m->dly_w + 1u) & (MNA_DELAY_MAX_SAMPLES - 1u);
                m->dly_last_l = dl;
                m->dly_last_r = dr;
            }
            sum_l += m->dly_last_l * m->dly_mix_sm;
            sum_r += m->dly_last_r * m->dly_mix_sm;
        }

        if (run_rev) {
            m->rev_mix_sm += (rev_mix_t - m->rev_mix_sm) * 0.008f;
            if ((m->rev_decim ^= 1u) == 0u) {
                float x0 = m->rev_b0[m->rev_i0];
                float x1 = m->rev_b1[m->rev_i1];
                float x2 = m->rev_b2[m->rev_i2];
                float x3 = m->rev_b3[m->rev_i3];
                m->rev_lp[0] = mna_flush_denormal(x0 * rev_one_m_damp + m->rev_lp[0] * rev_damp);
                m->rev_lp[1] = mna_flush_denormal(x1 * rev_one_m_damp + m->rev_lp[1] * rev_damp);
                m->rev_lp[2] = mna_flush_denormal(x2 * rev_one_m_damp + m->rev_lp[2] * rev_damp);
                m->rev_lp[3] = mna_flush_denormal(x3 * rev_one_m_damp + m->rev_lp[3] * rev_damp);
                float a = m->rev_lp[0], b = m->rev_lp[1], c = m->rev_lp[2], d = m->rev_lp[3];
                float y0 = 0.5f * (a + b + c + d);
                float y1 = 0.5f * (a - b + c - d);
                float y2 = 0.5f * (a + b - c - d);
                float y3 = 0.5f * (a - b - c + d);
                float in_rl = 0.42f * sum_l + 0.14f * sum_r;
                float in_rr = 0.42f * sum_r + 0.14f * sum_l;
                m->rev_b0[m->rev_i0] = mna_flush_denormal(in_rl + y0 * rev_fb);
                m->rev_b1[m->rev_i1] = mna_flush_denormal(in_rr + y1 * rev_fb);
                m->rev_b2[m->rev_i2] = mna_flush_denormal(in_rl + y2 * rev_fb);
                m->rev_b3[m->rev_i3] = mna_flush_denormal(in_rr + y3 * rev_fb);
                if (++m->rev_i0 >= MNA_REV_D0) m->rev_i0 = 0u;
                if (++m->rev_i1 >= MNA_REV_D1) m->rev_i1 = 0u;
                if (++m->rev_i2 >= MNA_REV_D2) m->rev_i2 = 0u;
                if (++m->rev_i3 >= MNA_REV_D3) m->rev_i3 = 0u;
                m->rev_last_l = (y0 + y2 * 0.85f - y1 * 0.25f) * 0.56f;
                m->rev_last_r = (y1 + y3 * 0.85f - y0 * 0.25f) * 0.56f;
            }
            sum_l += m->rev_last_l * m->rev_mix_sm;
            sum_r += m->rev_last_r * m->rev_mix_sm;
        }

        /* Master Bus Glue + Brickwall Limiter */
        float al = (sum_l < 0.0f ? -sum_l : sum_l);
        float ar = (sum_r < 0.0f ? -sum_r : sum_r);
        float pk = (al > ar) ? al : ar;
        if (pk > m->comp_env) m->comp_env += (pk - m->comp_env) * 0.008f;
        else m->comp_env += (pk - m->comp_env) * 0.0004f;
        float glue_g = 1.0f;
        if (m->comp_env > 0.65f) {
            glue_g = mna_clampf(1.0f - (m->comp_env - 0.65f) * 0.52f, 0.55f, 1.0f);
        }
        sum_l = mna_sanitize(mna_soft_clip(sum_l * glue_g * 0.74f * mg));
        sum_r = mna_sanitize(mna_soft_clip(sum_r * glue_g * 0.74f * mg));
        sum_l = mna_clampf(sum_l, -0.985f, 0.985f);
        sum_r = mna_clampf(sum_r, -0.985f, 0.985f);

        out_lr[i * 2u]      = sum_l;
        out_lr[i * 2u + 1u] = sum_r;

        float mp = (sum_l < 0.0f ? -sum_l : sum_l);
        if (mp > blk_mpk) blk_mpk = mp;

        if ((i & 7u) == 0u) {
            m->scope[m->scope_w & 63u] = 0.5f * (sum_l + sum_r);
            m->scope_w = (uint8_t)((m->scope_w + 1u) & 63u);
        }
    }

    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        if (blk_pk[t] > m->peak[t]) m->peak[t] = blk_pk[t];
        else m->peak[t] *= pk_decay;
    }
    if (blk_mpk > m->master_peak) m->master_peak = blk_mpk;
    else m->master_peak *= pk_decay;
}
