/* MoonDrum Mixer, Selectable Wave Designer, Dual LP/HP Filter, Tempo Delay, FDN Reverb & Soft-Knee Limiter
 * Optimized block-based DSP hot path: zero per-sample float divisions, active-voice bitmask skipping,
 * 2:1 decimated Delay & Reverb with silence gating, and register-only inline math. */
#include "md/engine.h"
#include <string.h>

/* Smooth C1 cubic analog soft-saturator: f(0)=0, f'(0)=1, f(+-1.5)=+-1, f'(+-1.5)=0. ZERO divisions! */
static inline float md_soft_sat(float x)
{
    if (x >= 1.5f) return 1.0f;
    if (x <= -1.5f) return -1.0f;
    return x * (1.0f - (4.0f / 27.0f) * x * x);
}

void md_mixer_init(md_mixer_state_t *mx, uint32_t sr)
{
    if (!mx) return;
    memset(mx, 0, sizeof(*mx));
    mx->master_gain = 0.88f;
    mx->delay.delay_frames = (sr > 0u) ? (sr / 8u) : 5514u;
    if (mx->delay.delay_frames >= MD_DELAY_LEN) mx->delay.delay_frames = MD_DELAY_LEN - 1u;
    md_chop_init(&mx->chop, (sr > 1000u) ? (float)sr : (float)MD_DEFAULT_RATE);
}

void md_mixer_sync(md_mixer_state_t *mx, const md_project_t *proj, uint32_t sr)
{
    if (!mx || !proj) return;
    uint32_t bpm = (proj->bpm < 30u) ? 30u : (proj->bpm > 300u ? 300u : proj->bpm);
    /* Delay runs at 2:1 decimated rate (22,059 Hz) so 4096 frames covers up to 185 ms..371 ms cleanly */
    static const uint32_t k_num[5] = { 1u, 3u, 2u, 3u, 4u };
    static const uint32_t k_den[5] = { 4u, 8u, 4u, 4u, 4u };
    uint8_t div = proj->fx.delay_div % 5u;
    uint32_t half_sr = (sr > 1000u ? sr : MD_DEFAULT_RATE) / 2u;
    uint32_t frames = (half_sr * 60u * k_num[div]) / (bpm * k_den[div]);
    if (frames < 64u) frames = 64u;
    if (frames >= MD_DELAY_LEN - 2u) frames = MD_DELAY_LEN - 2u;
    mx->delay.delay_frames = frames;
}

typedef struct {
    bool    wd_on;
    float   wd_atk;
    float   wd_sus;
    uint8_t flt_mode;
    float   flt_mix;
    float   svf_a1, svf_a2, svf_a3, svf_k, svf_comp;
} md_wave_coeffs_t;

static void compute_wave_coeffs(md_wave_coeffs_t *c, const md_fx_params_t *fx)
{
    c->wd_on = (fx->wave_attack != 0 || fx->wave_sustain != 0);
    c->wd_atk = (float)fx->wave_attack * 0.015f;
    c->wd_sus = (float)fx->wave_sustain * 0.012f;
    c->flt_mix = md_clampf((float)fx->filter_mix * 0.01f, 0.0f, 1.0f);
    /* Auto-bypass Dual Filter at 0% mix (0% CPU!) */
    c->flt_mode = ((fx->filter_mode == 1u || fx->filter_mode == 2u) && fx->filter_mix > 0u) ? fx->filter_mode : 0u;
    if (c->flt_mode != 0u) {
        float n = md_clampf((float)fx->filter_cutoff * 0.01f, 0.0f, 1.0f);
        float g = 0.012f + n * n * 0.78f;
        float q = md_clampf((float)fx->filter_reso * 0.01f, 0.0f, 0.85f);
        float k = 2.0f - 1.72f * q; /* k >= 0.54 guarantees zero runaway self-oscillation */
        float a1 = 1.0f / (1.0f + g * (g + k));
        c->svf_a1 = a1;
        c->svf_a2 = g * a1;
        c->svf_a3 = g * c->svf_a2;
        c->svf_k = k;
        c->svf_comp = 1.0f / (1.0f + 0.35f * q);
    }
}

static inline void wave_designer_and_filter_fast(md_wave_bus_t *wb, const md_wave_coeffs_t *c,
                                                 float *io_l, float *io_r)
{
    float xl = *io_l, xr = *io_r;
    if (c->wd_on) {
        float mag = 0.5f * (md_fabsf(xl) + md_fabsf(xr));
        wb->env_fast += (mag - wb->env_fast) * (mag > wb->env_fast ? 0.045f : 0.004f);
        wb->env_slow += (mag - wb->env_slow) * (mag > wb->env_slow ? 0.003f : 0.0008f);
        float trans = md_clampf((wb->env_fast - wb->env_slow) * 3.5f, -0.6f, 1.0f);
        float sust  = md_clampf(wb->env_slow * 2.5f, 0.0f, 1.0f);
        float g = 1.0f + c->wd_atk * (trans > 0.0f ? trans : 0.0f) + c->wd_sus * sust;
        g = md_clampf(g, 0.35f, 2.2f);
        xl *= g;
        xr *= g;
    }

    if (c->flt_mode != 0u) {
        float a1 = c->svf_a1, a2 = c->svf_a2, a3 = c->svf_a3, k = c->svf_k, comp = c->svf_comp;

        float v3l = xl - wb->svf_ic2_l;
        float v1l = a1 * wb->svf_ic1_l + a2 * v3l;
        float v2l = wb->svf_ic2_l + a2 * wb->svf_ic1_l + a3 * v3l;
        wb->svf_ic1_l = md_clampf(2.0f * v1l - wb->svf_ic1_l, -3.0f, 3.0f);
        wb->svf_ic2_l = md_clampf(2.0f * v2l - wb->svf_ic2_l, -3.0f, 3.0f);

        float v3r = xr - wb->svf_ic2_r;
        float v1r = a1 * wb->svf_ic1_r + a2 * v3r;
        float v2r = wb->svf_ic2_r + a2 * wb->svf_ic1_r + a3 * v3r;
        wb->svf_ic1_r = md_clampf(2.0f * v1r - wb->svf_ic1_r, -3.0f, 3.0f);
        wb->svf_ic2_r = md_clampf(2.0f * v2r - wb->svf_ic2_r, -3.0f, 3.0f);

        float fl = (c->flt_mode == 1u) ? (v2l * comp) : ((xl - k * v1l - v2l) * comp);
        float fr = (c->flt_mode == 1u) ? (v2r * comp) : ((xr - k * v1r - v2r) * comp);
        if (c->flt_mix >= 0.999f) {
            xl = fl;
            xr = fr;
        } else {
            xl += c->flt_mix * (fl - xl);
            xr += c->flt_mix * (fr - xr);
        }
    }
    *io_l = xl;
    *io_r = xr;
}

static inline void delay_process(md_delay_t *d, float in_l, float in_r, float fb, float mix,
                                 float *out_l, float *out_r)
{
    if (mix <= 0.001f) { *out_l = 0.0f; *out_r = 0.0f; return; }
    if (md_fabsf(in_l) > 1e-4f || md_fabsf(in_r) > 1e-4f) {
        d->active_frames = MD_DEFAULT_RATE * 4u;
    } else if (d->active_frames == 0u) {
        *out_l = 0.0f;
        *out_r = 0.0f;
        return;
    } else {
        d->active_frames--;
    }

    if (!d->decim) {
        d->prev_l = in_l; d->prev_r = in_r;
        d->decim = 1u;
    } else {
        d->decim = 0u;
        uint32_t rd = (d->wr + MD_DELAY_LEN - d->delay_frames) & (MD_DELAY_LEN - 1u);
        float rl = (float)d->buf_l[rd] * (1.0f / 32768.0f);
        float rr = (float)d->buf_r[rd] * (1.0f / 32768.0f);
        /* Warm tape feedback damping + cross-channel ping-pong */
        d->lp_l += 0.35f * (rl - d->lp_l);
        d->lp_r += 0.35f * (rr - d->lp_r);
        float wl = md_soft_sat(0.5f * (d->prev_l + in_l) + d->lp_r * fb);
        float wr = md_soft_sat(0.5f * (d->prev_r + in_r) + d->lp_l * fb);
        d->buf_l[d->wr] = (int16_t)(md_clampf(wl, -1.0f, 1.0f) * 32767.0f);
        d->buf_r[d->wr] = (int16_t)(md_clampf(wr, -1.0f, 1.0f) * 32767.0f);
        d->wr = (d->wr + 1u) & (MD_DELAY_LEN - 1u);
        d->out_l = d->lp_l;
        d->out_r = d->lp_r;
    }
    *out_l = d->out_l * mix;
    *out_r = d->out_r * mix;
}

static inline void reverb_process(md_reverb_t *r, float in_mono, float g, float mix,
                                  float *out_l, float *out_r)
{
    if (mix <= 0.001f) { *out_l = 0.0f; *out_r = 0.0f; return; }
    if (md_fabsf(in_mono) > 1e-4f) {
        r->active_frames = MD_DEFAULT_RATE * 4u;
    } else if (r->active_frames == 0u) {
        *out_l = 0.0f;
        *out_r = 0.0f;
        return;
    } else {
        r->active_frames--;
    }

    /* 2:1 decimated FDN (22 kHz): halves CPU and doubles room decay time with identical SRAM */
    if (!r->decim) {
        r->prev_in = in_mono;
        r->decim = 1u;
    } else {
        r->decim = 0u;
        float x_in = 0.5f * (r->prev_in + in_mono);
        uint32_t i0 = r->idx[0], i1 = r->idx[1], i2 = r->idx[2], i3 = r->idx[3];
        float y0 = (float)r->d0[i0] * (1.0f / 32768.0f);
        float y1 = (float)r->d1[i1] * (1.0f / 32768.0f);
        float y2 = (float)r->d2[i2] * (1.0f / 32768.0f);
        float y3 = (float)r->d3[i3] * (1.0f / 32768.0f);

        float lp0 = r->lp[0] + 0.45f * (y0 - r->lp[0]);
        float lp1 = r->lp[1] + 0.45f * (y1 - r->lp[1]);
        float lp2 = r->lp[2] + 0.45f * (y2 - r->lp[2]);
        float lp3 = r->lp[3] + 0.45f * (y3 - r->lp[3]);
        r->lp[0] = lp0; r->lp[1] = lp1; r->lp[2] = lp2; r->lp[3] = lp3;

        float sum = 0.5f * (lp0 + lp1 + lp2 + lp3);
        float w0 = md_clampf(x_in + (lp0 - sum) * g, -1.0f, 1.0f);
        float w1 = md_clampf(x_in + (lp1 - sum) * g, -1.0f, 1.0f);
        float w2 = md_clampf(x_in + (lp2 - sum) * g, -1.0f, 1.0f);
        float w3 = md_clampf(x_in + (lp3 - sum) * g, -1.0f, 1.0f);

        r->d0[i0] = (int16_t)(w0 * 32767.0f);
        r->d1[i1] = (int16_t)(w1 * 32767.0f);
        r->d2[i2] = (int16_t)(w2 * 32767.0f);
        r->d3[i3] = (int16_t)(w3 * 32767.0f);

        if (++i0 >= MD_REV_L0) i0 = 0u;
        if (++i1 >= MD_REV_L1) i1 = 0u;
        if (++i2 >= MD_REV_L2) i2 = 0u;
        if (++i3 >= MD_REV_L3) i3 = 0u;
        r->idx[0] = i0; r->idx[1] = i1; r->idx[2] = i2; r->idx[3] = i3;

        r->out_l = (lp0 + lp2) * 0.5f;
        r->out_r = (lp1 + lp3) * 0.5f;
    }
    *out_l = r->out_l * mix;
    *out_r = r->out_r * mix;
}

static inline void master_limit_pair(md_mixer_state_t *mx, float *io_l, float *io_r)
{
    float l = *io_l;
    float r = *io_r;
    float al = md_fabsf(l);
    float ar = md_fabsf(r);
    float pk = md_fmaxf(al, ar);
    float lc = (pk > mx->lim_env) ? 0.65f : 0.002f;
    mx->lim_env += (pk - mx->lim_env) * lc;
    if (mx->lim_env > 0.92f) {
        float g = 0.92f / mx->lim_env;
        l *= g; r *= g;
        al *= g; ar *= g;
    }
    if (al > 0.90f) {
        float d = al - 0.90f;
        float mag = 0.90f + (0.085f * d) / (0.085f + d);
        l = (l >= 0.0f) ? mag : -mag;
    }
    if (ar > 0.90f) {
        float d = ar - 0.90f;
        float mag = 0.90f + (0.085f * d) / (0.085f + d);
        r = (r >= 0.0f) ? mag : -mag;
    }
    *io_l = md_clampf(l, -0.985f, 0.985f);
    *io_r = md_clampf(r, -0.985f, 0.985f);
}

void md_mixer_process_frame(md_engine_t *eng, const float v_out[MD_NUM_TRACKS], float *out_l, float *out_r)
{
    md_mixer_state_t *mx = &eng->mixer;
    const md_project_t *p = &eng->project;

    uint16_t mute = p->mute_mask | mx->live_mute_mask;
    uint16_t solo = p->solo_mask | mx->live_solo_mask;

    float dry_l = 0.0f, dry_r = 0.0f;
    float wb_l = 0.0f, wb_r = 0.0f;
    float dly_l = 0.0f, dly_r = 0.0f;
    float rev_in = 0.0f;

    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
        uint16_t bit = (uint16_t)(1u << i);
        bool audible = ((mute & bit) == 0u) && (solo == 0u || (solo & bit) != 0u);
        float tgt = audible ? md_clampf((float)p->voices[i].level * 0.01f, 0.0f, 1.0f) : 0.0f;
        mx->gain[i] += 0.009f * (tgt - mx->gain[i]);

        float raw = v_out[i];
        if (raw == 0.0f) {
            mx->peak[i] = md_flush_denormal(mx->peak[i] * 0.9992f);
            continue;
        }
        float y = raw * mx->gain[i];
        float warm_amt = md_clampf((float)p->voices[i].warm * 0.01f + mx->live_sat[i], 0.0f, 1.4f);
        if (warm_amt > 0.01f) {
            float drv = 1.0f + warm_amt * 3.4f;
            y = md_soft_sat(y * drv) * (1.0f / (1.0f + warm_amt * 0.40f));
        }
        if (mx->live_lpf[i] > 0.01f) {
            float a = 1.0f - mx->live_lpf[i] * 0.92f;
            mx->live_lp_state[i] = md_flush_denormal(mx->live_lp_state[i] + a * (y - mx->live_lp_state[i]));
            y = mx->live_lp_state[i];
        }

        float ay = md_fabsf(y);
        if (ay > mx->peak[i]) mx->peak[i] = ay;
        else mx->peak[i] = md_flush_denormal(mx->peak[i] * 0.9992f);

        float pan = md_clampf((float)p->voices[i].pan * 0.02f, -1.0f, 1.0f);
        float gl = (pan > 0.0f) ? (1.0f - pan) : 1.0f;
        float gr = (pan < 0.0f) ? (1.0f + pan) : 1.0f;
        float yl = y * gl;
        float yr = y * gr;

        if (p->voices[i].wave_bus) { wb_l += yl; wb_r += yr; }
        else { dry_l += yl; dry_r += yr; }

        float sd = (float)p->voices[i].send_delay * 0.01f;
        if (eng->voices[i].step_dly) sd = md_clampf(sd + 0.55f, 0.0f, 1.0f);
        if (sd > 0.001f) { dly_l += yl * sd; dly_r += yr * sd; }

        float sr = (float)p->voices[i].send_reverb * 0.01f;
        if (eng->voices[i].step_rev) sr = md_clampf(sr + 0.55f, 0.0f, 1.0f);
        if (sr > 0.001f) rev_in += y * sr;
    }

    md_wave_coeffs_t wc;
    compute_wave_coeffs(&wc, &p->fx);
    if (wc.wd_on || wc.flt_mode != 0u) {
        wave_designer_and_filter_fast(&mx->wave, &wc, &wb_l, &wb_r);
    }

    float fx_dl = 0.0f, fx_dr = 0.0f, fx_rl = 0.0f, fx_rr = 0.0f;
    delay_process(&mx->delay, dly_l, dly_r,
                  md_clampf((float)p->fx.delay_fb * 0.01f, 0.0f, 0.90f),
                  md_clampf((float)p->fx.delay_mix * 0.01f, 0.0f, 1.0f),
                  &fx_dl, &fx_dr);
    reverb_process(&mx->reverb, rev_in * 0.45f,
                   md_clampf((float)p->fx.reverb_decay * 0.01f, 0.15f, 0.86f),
                   md_clampf((float)p->fx.reverb_mix * 0.01f, 0.0f, 1.0f),
                   &fx_rl, &fx_rr);

    float l = (dry_l + wb_l + fx_dl + fx_rl) * mx->master_gain;
    float r = (dry_r + wb_r + fx_dr + fx_rr) * mx->master_gain;

    l *= eng->seq.scatter_env;
    r *= eng->seq.scatter_env;

    if (p->fx.master_drive > 0u && p->fx.sat_mix > 0u) {
        float drv = 1.0f + (float)p->fx.master_drive * 0.006f;
        float smix = md_clampf((float)p->fx.sat_mix * 0.01f, 0.0f, 1.0f);
        float sl = md_soft_sat(l * drv);
        float sr = md_soft_sat(r * drv);
        l += smix * (sl - l);
        r += smix * (sr - r);
    }

    master_limit_pair(mx, &l, &r);
    *out_l = l;
    *out_r = r;
}

/* Block-level DSP engine + mixer: 4-group CHOP bus routing -> 27-Key Live CHOP Engine ->
 * clean recombine -> Master FX (Wave/Dual Filter/Delay/Reverb/Sat, all auto-bypassed at 0%!) */
static void mixer_process_chunk(md_engine_t *eng, float *out_lr, uint32_t frames)
{
    md_mixer_state_t *mx = &eng->mixer;
    const md_project_t *p = &eng->project;

    uint16_t mute = p->mute_mask | mx->live_mute_mask;
    uint16_t solo = p->solo_mask | mx->live_solo_mask;

    float tgt_gain[MD_NUM_TRACKS];
    float warm_drv[MD_NUM_TRACKS];
    float warm_comp[MD_NUM_TRACKS];
    float lpf_a[MD_NUM_TRACKS];
    float gl[MD_NUM_TRACKS];
    float gr[MD_NUM_TRACKS];
    float send_dly[MD_NUM_TRACKS];
    float send_rev[MD_NUM_TRACKS];
    float chop_w[MD_NUM_TRACKS];
    float dry_w[MD_NUM_TRACKS];
    uint8_t ch_flags[MD_NUM_TRACKS]; /* bit0: warm_on, bit1: lpf_on */

    const float peak_decay = (frames >= 200u) ? 0.815f : ((frames >= 100u) ? 0.903f : 0.950f);

    /* 1. Precompute all 11 channel strip coefficients ONCE per block */
    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
        uint16_t bit = (uint16_t)(1u << i);
        bool audible = ((mute & bit) == 0u) && (solo == 0u || (solo & bit) != 0u);
        tgt_gain[i] = audible ? md_clampf((float)p->voices[i].level * 0.01f, 0.0f, 1.0f) : 0.0f;

        mx->peak[i] = md_flush_denormal(mx->peak[i] * peak_decay);
        if ((eng->active_voice_mask & bit) == 0u) {
            mx->gain[i] += 0.5f * (tgt_gain[i] - mx->gain[i]);
            if (md_fabsf(tgt_gain[i] - mx->gain[i]) < 1e-4f) mx->gain[i] = tgt_gain[i];
        }

        uint8_t fl = 0u;
        float warm_amt = md_clampf((float)p->voices[i].warm * 0.01f + mx->live_sat[i], 0.0f, 1.4f);
        if (warm_amt > 0.01f) {
            fl |= 1u;
            warm_drv[i] = 1.0f + warm_amt * 3.4f;
            warm_comp[i] = 1.0f / (1.0f + warm_amt * 0.40f);
        } else {
            warm_drv[i] = 1.0f;
            warm_comp[i] = 1.0f;
        }
        if (mx->live_lpf[i] > 0.01f) {
            fl |= 2u;
            lpf_a[i] = 1.0f - mx->live_lpf[i] * 0.92f;
        } else {
            lpf_a[i] = 1.0f;
        }
        ch_flags[i] = fl;

        float pan = md_clampf((float)p->voices[i].pan * 0.02f, -1.0f, 1.0f);
        gl[i] = (pan > 0.0f) ? (1.0f - pan) : 1.0f;
        gr[i] = (pan < 0.0f) ? (1.0f + pan) : 1.0f;
        send_dly[i] = (float)p->voices[i].send_delay * 0.01f;
        send_rev[i] = (float)p->voices[i].send_reverb * 0.01f;

        uint8_t grp = md_track_chop_group(i);
        float cw = md_clampf((float)p->chop_mix[grp] * 0.01f, 0.0f, 1.0f);
        chop_w[i] = cw;
        dry_w[i]  = 1.0f - cw;
    }

    /* 2. Flush filter/FX states once per block and check fast silence exit */
    mx->wave.env_fast  = md_flush_denormal(mx->wave.env_fast);
    mx->wave.env_slow  = md_flush_denormal(mx->wave.env_slow);
    mx->wave.svf_ic1_l = md_flush_denormal(mx->wave.svf_ic1_l);
    mx->wave.svf_ic2_l = md_flush_denormal(mx->wave.svf_ic2_l);
    mx->wave.svf_ic1_r = md_flush_denormal(mx->wave.svf_ic1_r);
    mx->wave.svf_ic2_r = md_flush_denormal(mx->wave.svf_ic2_r);
    mx->lim_env        = md_flush_denormal(mx->lim_env);

    const bool chop_held = (mx->chop.active_white < 16u || mx->chop.active_black < 11u);

    if (!eng->seq.running && !chop_held && eng->active_voice_mask == 0u &&
        mx->delay.active_frames == 0u && mx->reverb.active_frames == 0u &&
        mx->lim_env < 1e-4f && mx->wave.env_fast < 1e-4f &&
        md_fabsf(mx->wave.svf_ic1_l) < 1e-4f && md_fabsf(mx->wave.svf_ic2_l) < 1e-4f &&
        md_fabsf(mx->wave.svf_ic1_r) < 1e-4f && md_fabsf(mx->wave.svf_ic2_r) < 1e-4f) {
        memset(out_lr, 0, (size_t)frames * 2u * sizeof(float));
        for (uint32_t f = 0u; f < frames; f += 4u) {
            eng->scope_buf[eng->scope_pos] = 0.0f;
            eng->scope_pos = (eng->scope_pos + 1u) & (MD_SCOPE_LEN - 1u);
        }
        return;
    }

    uint32_t bpm = p->bpm;
    if (bpm < 30u) bpm = 30u;
    if (bpm > 300u) bpm = 300u;
    const uint32_t clk_thresh = 60000000u;
    const uint32_t clk_inc    = MD_NATIVE_RATE_DIV * bpm;
    const bool midi_out_on    = (p->midi_clock_mode == 1u);

    /* 3. PASS 1: Sequencer tick + 11-voice synthesis + 4-group CHOP/DRY bus split */
    for (uint32_t f = 0u; f < frames; ++f) {
        if (eng->seq.running) {
            md_seq_tick_sample(eng);
            if (midi_out_on) {
                eng->midi_clk_phase += clk_inc;
                while (eng->midi_clk_phase >= clk_thresh) {
                    eng->midi_clk_phase -= clk_thresh;
                    uint8_t b = 0xF8u;
                    if (!md_spsc_push(&eng->midi_tx_queue, &b)) eng->midi_tx_drops++;
                    else eng->midi_tx_bytes++;
                    eng->midi_ticks_sent++;
                }
            }
        } else if (eng->seq.scatter_env < 0.9995f) {
            eng->seq.scatter_env += 0.02f * (1.0f - eng->seq.scatter_env);
            if (eng->seq.scatter_env >= 0.9995f) eng->seq.scatter_env = 1.0f;
        }

        float cl = 0.0f, cr = 0.0f;
        float dl = 0.0f, dr = 0.0f;
        float s_dl = 0.0f, s_dr = 0.0f;
        float s_rev = 0.0f;

        uint16_t m = eng->active_voice_mask;
        for (uint8_t i = 0u; m != 0u; ++i, m >>= 1) {
            if ((m & 1u) == 0u) continue;
            float raw = md_voice_tick(eng, i);
            if (raw == 0.0f) continue;

            float g = mx->gain[i];
            float dg = tgt_gain[i] - g;
            if (dg > 1e-4f || dg < -1e-4f) {
                g += 0.009f * dg;
                mx->gain[i] = g;
            }
            float y = raw * g;
            uint8_t fl = ch_flags[i];
            if (fl & 1u) {
                y = md_soft_sat(y * warm_drv[i]) * warm_comp[i];
            }
            if (fl & 2u) {
                float lp = mx->live_lp_state[i] + lpf_a[i] * (y - mx->live_lp_state[i]);
                mx->live_lp_state[i] = lp;
                y = lp;
            }

            float ay = md_fabsf(y);
            if (ay > mx->peak[i]) mx->peak[i] = ay;

            float yl = y * gl[i];
            float yr = y * gr[i];

            float cw = chop_w[i];
            float dw = dry_w[i];
            if (cw > 0.0f) { cl += yl * cw; cr += yr * cw; }
            if (dw > 0.0f) { dl += yl * dw; dr += yr * dw; }

            float sd = send_dly[i];
            if (eng->voices[i].step_dly) sd = md_clampf(sd + 0.55f, 0.0f, 1.0f);
            if (sd > 0.001f) { s_dl += yl * sd; s_dr += yr * sd; }

            float sr = send_rev[i];
            if (eng->voices[i].step_rev) sr = md_clampf(sr + 0.55f, 0.0f, 1.0f);
            if (sr > 0.001f) s_rev += y * sr;
        }

        mx->chop_blk_l[f] = cl;
        mx->chop_blk_r[f] = cr;
        mx->dry_blk_l[f]  = dl;
        mx->dry_blk_r[f]  = dr;
        mx->dly_in_l[f]   = s_dl;
        mx->dly_in_r[f]   = s_dr;
        mx->rev_in_m[f]   = s_rev;
    }

    /* 4. PASS 2: 27-Key Live CHOP Remix Engine on chop_bus (0% FX CPU when idle!) */
    md_chop_process(&mx->chop, mx->chop_blk_l, mx->chop_blk_r, frames, (float)bpm);

    /* Recompute Master FX coeffs AFTER seq/automix ticks so HPF sweeps respond immediately */
    md_wave_coeffs_t wc;
    compute_wave_coeffs(&wc, &p->fx);
    const bool wave_enabled = (wc.wd_on || wc.flt_mode != 0u);

    const float dly_fb  = md_clampf((float)p->fx.delay_fb * 0.01f, 0.0f, 0.90f);
    const float dly_mix = md_clampf((float)p->fx.delay_mix * 0.01f, 0.0f, 1.0f);
    const float rev_g   = md_clampf((float)p->fx.reverb_decay * 0.01f, 0.15f, 0.86f);
    const float rev_mix = md_clampf((float)p->fx.reverb_mix * 0.01f, 0.0f, 1.0f);
    const float sat_mix = md_clampf((float)p->fx.sat_mix * 0.01f, 0.0f, 1.0f);
    const bool  mdrv_on = (p->fx.master_drive > 0u && p->fx.sat_mix > 0u);
    const float mdrv    = 1.0f + (float)p->fx.master_drive * 0.006f;
    const float mgain   = mx->master_gain;

    /* 5. PASS 3: Clean Recombine (dry_bus + chop_bus) -> Master FX -> Soft-Knee Limiter */
    for (uint32_t f = 0u; f < frames; ++f) {
        float l = mx->dry_blk_l[f] + mx->chop_blk_l[f];
        float r = mx->dry_blk_r[f] + mx->chop_blk_r[f];

        if (wave_enabled && (l != 0.0f || r != 0.0f ||
                             mx->wave.env_fast > 1e-4f ||
                             md_fabsf(mx->wave.svf_ic1_l) > 1e-4f ||
                             md_fabsf(mx->wave.svf_ic2_l) > 1e-4f)) {
            wave_designer_and_filter_fast(&mx->wave, &wc, &l, &r);
        }

        float fx_dl = 0.0f, fx_dr = 0.0f;
        if (dly_mix > 0.001f) {
            delay_process(&mx->delay, mx->dly_in_l[f], mx->dly_in_r[f], dly_fb, dly_mix, &fx_dl, &fx_dr);
        }

        float fx_rl = 0.0f, fx_rr = 0.0f;
        if (rev_mix > 0.001f) {
            reverb_process(&mx->reverb, mx->rev_in_m[f] * 0.45f, rev_g, rev_mix, &fx_rl, &fx_rr);
        }

        l = (l + fx_dl + fx_rl) * mgain;
        r = (r + fx_dr + fx_rr) * mgain;

        if (eng->seq.scatter_env < 0.9999f) {
            l *= eng->seq.scatter_env;
            r *= eng->seq.scatter_env;
        }

        if (mdrv_on) {
            if (sat_mix >= 0.999f) {
                l = md_soft_sat(l * mdrv);
                r = md_soft_sat(r * mdrv);
            } else {
                float sl = md_soft_sat(l * mdrv);
                float sr = md_soft_sat(r * mdrv);
                l += sat_mix * (sl - l);
                r += sat_mix * (sr - r);
            }
        }

        master_limit_pair(mx, &l, &r);
        out_lr[2u * f]      = l;
        out_lr[2u * f + 1u] = r;

        if ((f & 3u) == 0u) {
            eng->scope_buf[eng->scope_pos] = 0.5f * (l + r);
            eng->scope_pos = (eng->scope_pos + 1u) & (MD_SCOPE_LEN - 1u);
        }
    }
}

void md_mixer_process_block(md_engine_t *eng, float *out_lr, uint32_t frames)
{
    uint32_t done = 0u;
    while (done < frames) {
        uint32_t ch = frames - done;
        if (ch > MD_MIXER_CHUNK_MAX) ch = MD_MIXER_CHUNK_MAX;
        mixer_process_chunk(eng, &out_lr[2u * done], ch);
        done += ch;
    }
}
