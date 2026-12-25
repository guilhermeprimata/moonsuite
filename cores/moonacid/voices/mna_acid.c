/* MOONACID v2.0 Track 2 (ACID A) & Track 3 (ACID B) — ZDF Diode-Ladder Acid Voice
 * Authentic 18/24 dB coupled diode-ladder, PolyBLEP Saw/Hollow Square, Accent sweep capacitor
 * with ~10 ms wow bloom, ~60 ms RC Slide, Overdrive, zero per-sample float divisions!
 * ACID A: strict mono <120 Hz club sub. ACID B: HPF >=130 Hz + subtle Haas stereo spread. */
#include "mna/acid.h"
#include "mna/voices.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

static float acid_overdrive_nl(float x, float drive, void *ctx)
{
    (void)ctx;
    return mna_sat_asym_diode(x, drive);
}

void mna_acid_init(mna_acid_voice_t *v, float sample_rate)
{
    if (!v) return;
    memset(v, 0, sizeof(*v));
    v->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;

    v->params.waveform        = MNA_ACID_WAVE_SAW;
    v->params.tuning_semi     = 0.0f;
    v->params.cutoff_hz       = 600.0f;
    v->params.resonance       = 0.55f;
    v->params.env_mod         = 0.65f;
    v->params.decay_ms        = 320.0f;
    v->params.accent_amt      = 0.75f;
    v->params.overdrive       = 0.15f;
    v->params.filter_18db     = true;
    v->params.extended_mode   = false;
    v->params.accent_decay_ms = 180.0f;
    v->params.filter_tracking = 0.0f;
    v->params.soft_attack_ms  = 1.5f;

    mna_osc_init(&v->osc);
    mna_diode_init(&v->filter);
    mna_env_init(&v->meg_env);
    mna_env_init(&v->vca_env);
    mna_os2x_init(&v->os2x);
    mna_onepole_init(&v->pre_hp);
    mna_onepole_set(&v->pre_hp, 42.0f, v->sample_rate);
    mna_onepole_init(&v->dc_block);
    mna_onepole_set(&v->dc_block, 20.0f, v->sample_rate);

    v->curr_midi          = 36.0f;
    v->target_midi        = 36.0f;
    v->slide_coeff        = 1.0f - expf(-1.0f / (0.060f * v->sample_rate)); /* ~60 ms RC slide */
    v->accent_sweep_decay = expf(-1.0f / (0.180f * v->sample_rate));
    v->accent_wow         = 0.0f;
    v->accent_wow_coeff   = 1.0f - expf(-1.0f / (0.010f * v->sample_rate)); /* ~10 ms wow bloom */

    mna_smooth_init(&v->sm_cutoff,  v->params.cutoff_hz, 4.0f, v->sample_rate);
    mna_smooth_init(&v->sm_reso,    v->params.resonance, 4.0f, v->sample_rate);
    mna_smooth_init(&v->sm_env_mod, v->params.env_mod,   4.0f, v->sample_rate);
    mna_smooth_init(&v->sm_drive,   v->params.overdrive, 4.0f, v->sample_rate);
}

void mna_acid_set_params(mna_acid_voice_t *v, const mna_acid_params_t *p)
{
    if (!v || !p) return;
    v->params = *p;
    v->control_div = 0u;
    v->params.cutoff_hz       = mna_clampf(p->cutoff_hz, 30.0f, 16000.0f);
    v->params.resonance       = mna_clampf(p->resonance, 0.0f, 1.0f);
    v->params.env_mod         = mna_clampf(p->env_mod, 0.0f, 1.0f);
    float max_dec             = p->extended_mode ? 3000.0f : 1200.0f;
    v->params.decay_ms        = mna_clampf(p->decay_ms, 50.0f, max_dec);
    v->params.accent_amt      = mna_clampf(p->accent_amt, 0.0f, 1.0f);
    v->params.overdrive       = mna_clampf(p->overdrive, 0.0f, 1.0f);
    v->params.accent_decay_ms = mna_clampf(p->accent_decay_ms, 40.0f, 900.0f);
    v->params.filter_tracking = mna_clampf(p->filter_tracking, 0.0f, 1.0f);
    v->params.soft_attack_ms  = mna_clampf(p->soft_attack_ms, 1.0f, 50.0f);

    v->filter.mode_18db = v->params.filter_18db ? 1 : 0;
    v->accent_sweep_decay = expf(-1.0f / ((v->params.accent_decay_ms * 0.001f) * v->sample_rate));

    mna_smooth_set_target(&v->sm_cutoff,  v->params.cutoff_hz);
    mna_smooth_set_target(&v->sm_reso,    v->params.resonance);
    mna_smooth_set_target(&v->sm_env_mod, v->params.env_mod);
    mna_smooth_set_target(&v->sm_drive,   v->params.overdrive);
}

void mna_acid_note_on(mna_acid_voice_t *v, uint8_t midi_note, bool accent, bool slide)
{
    if (!v) return;
    bool was_sliding = v->sliding && v->gate_active;
    v->target_midi = (float)midi_note;
    v->control_div = 0u;
    if (!was_sliding) {
        v->curr_midi = v->target_midi;
    }
    v->sliding = slide;
    v->gate_active = true;

    if (!was_sliding) {
        float meg_decay = v->params.decay_ms;
        if (accent) {
            meg_decay = (meg_decay < 175.0f) ? meg_decay : 175.0f;
            float add = 0.65f + 0.35f * v->params.accent_amt;
            v->accent_sweep_cap = mna_clampf(v->accent_sweep_cap * 0.55f + add, 0.0f, 1.85f);
            v->accent_vca_boost = 1.0f + 0.55f * v->params.accent_amt;
        } else {
            v->accent_vca_boost = 1.0f;
        }

        float atk = v->params.extended_mode ? v->params.soft_attack_ms : 1.5f;
        float vca_decay = slide ? 750.0f : mna_clampf(140.0f + 0.55f * meg_decay, 165.0f, 420.0f);
        mna_env_set_times(&v->meg_env, 1.2f, meg_decay, v->sample_rate);
        mna_env_set_times(&v->vca_env, atk, vca_decay, v->sample_rate);
        mna_env_trigger(&v->meg_env, 1.0f);
        mna_env_trigger(&v->vca_env, 1.0f);
    }
}

void mna_acid_note_off(mna_acid_voice_t *v)
{
    if (!v) return;
    v->gate_active = false;
    v->sliding = false;
    mna_env_set_times(&v->vca_env, 1.2f, 24.0f, v->sample_rate);
    v->vca_env.stage = MNA_ENV_DECAY;
}

float mna_acid_tick(mna_acid_voice_t *v)
{
    if (!v) return 0.0f;

    if (v->vca_env.stage == MNA_ENV_IDLE && v->meg_env.stage == MNA_ENV_IDLE && !v->gate_active) {
        v->control_div = 0u;
        return 0.0f;
    }
    bool update = (v->control_div++ & 7u) == 0u;

    /* 1. RC Pitch Slide (~60 ms) */
    if (v->sliding) {
        v->curr_midi += (v->target_midi - v->curr_midi) * v->slide_coeff;
    } else {
        v->curr_midi = v->target_midi;
    }

    if (update) {
        float freq = mna_midi_to_hz(v->curr_midi + v->params.tuning_semi);
        mna_osc_set_freq(&v->osc, freq, v->sample_rate);
    }

    /* 2. Oscillator: bandlimited PolyBLEP saw or hollow woody 44% duty square (zero divisions!) */
    float osc_out;
    if (v->params.waveform == MNA_ACID_WAVE_SQUARE) {
        float p      = v->osc.phase;
        float dt     = v->osc.phase_inc;
        float inv_dt = v->osc.inv_phase_inc;
        const float duty = 0.44f;
        float sq = (p < duty) ? 1.0f : -1.0f;
        sq += mna_poly_blep_fast(p, dt, inv_dt);
        float p2 = p + (1.0f - duty);
        if (p2 >= 1.0f) p2 -= 1.0f;
        sq -= mna_poly_blep_fast(p2, dt, inv_dt);
        p += dt;
        if (p >= 1.0f) p -= 1.0f;
        v->osc.phase = p;
        osc_out = mna_onepole_hp(&v->pre_hp, sq * 0.92f);
    } else {
        float raw_saw = mna_osc_tick(&v->osc, MNA_WAVE_SAW);
        osc_out = mna_onepole_hp(&v->pre_hp, raw_saw * 1.05f);
    }

    /* 3. Envelopes + Accent "Wow" Sweep Capacitor */
    float meg = mna_env_tick(&v->meg_env);
    float amp = mna_env_tick(&v->vca_env);
    v->accent_sweep_cap = mna_flush_denormal(v->accent_sweep_cap * v->accent_sweep_decay);
    v->accent_wow = mna_flush_denormal(v->accent_wow + (v->accent_sweep_cap - v->accent_wow) * v->accent_wow_coeff);

    float base_cut = mna_smooth_tick(&v->sm_cutoff);
    float reso     = mna_smooth_tick(&v->sm_reso);
    float env_mod  = mna_smooth_tick(&v->sm_env_mod);
    float drive    = mna_smooth_tick(&v->sm_drive);

    if (update) {
        if (v->params.extended_mode && v->params.filter_tracking > 0.0f) {
            float track_ratio = mna_fast_exp2f(((v->curr_midi - 36.0f) * (1.0f / 12.0f)) * v->params.filter_tracking);
            base_cut *= track_ratio;
        }
        float floor_oct = -0.70f * env_mod;
        float mod_oct = floor_oct + (meg * env_mod * 5.0f) + (v->accent_wow * v->params.accent_amt * 2.6f);
        float eff_cutoff = mna_clampf(base_cut * mna_fast_exp2f(mod_oct), 35.0f, v->sample_rate * 0.42f);

        v->filter.drive = 1.0f + reso * 0.25f;
        mna_diode_set(&v->filter, eff_cutoff, reso, v->sample_rate);
    }
    float filt_out = mna_diode_tick(&v->filter, osc_out * 0.88f);

    /* 4. VCA + Clean-to-Screaming 2x Oversampled Diode Overdrive + DC Block */
    float vca_out = filt_out * amp * v->accent_vca_boost;
    float out;
    if (drive < 0.02f) {
        out = vca_out * 1.15f;
    } else {
        float od_gain = 1.0f + drive * 6.5f;
        out = mna_os2x_process(&v->os2x, vca_out, acid_overdrive_nl, od_gain, NULL) * 1.10f;
    }
    out = mna_onepole_hp(&v->dc_block, out);
    return mna_clampf(out * 0.85f, -1.5f, 1.5f);
}

/* ==================== UNIFIED TRACK 2 (ACID A) & TRACK 3 (ACID B) WRAPPER ==================== */

void mna_acid_track_init(mna_acid_track_t *at, float sr, bool is_acid_b)
{
    if (!at) return;
    memset(at, 0, sizeof(*at));
    at->is_acid_b = is_acid_b;
    mna_acid_init(&at->voice, sr);
    mna_onepole_init(&at->hpf_b);
    /* ACID B always high-passed >= 135 Hz so ACID A owns the mono club sub cleanly! */
    mna_onepole_set(&at->hpf_b, 145.0f, (sr > 8000.0f) ? sr : 44118.0f);
    at->last_preset = 255u;
    at->params_synced = false;
}

void mna_acid_track_sync(mna_acid_track_t *at, const mna_track_cfg_t *cfg)
{
    if (!at || !cfg) return;
    uint8_t raw_p = cfg->preset % MNA_NUM_PRESETS;
    uint8_t pr    = raw_p % 6u;
    uint8_t bank  = raw_p / 6u;
    if (at->params_synced && raw_p == at->last_preset &&
        cfg->p[0] == at->last_p[0] && cfg->p[1] == at->last_p[1] &&
        cfg->p[2] == at->last_p[2] && cfg->p[3] == at->last_p[3]) {
        return;
    }
    at->last_preset = raw_p;
    for (int i = 0; i < 4; ++i) at->last_p[i] = cfg->p[i];
    at->params_synced = true;

    mna_acid_params_t ap = at->voice.params;
    float cut_n = (float)cfg->p[0] * 0.01f;
    float res_n = (float)cfg->p[1] * 0.01f;
    float env_n = (float)cfg->p[2] * 0.01f;
    float dec_n = (float)cfg->p[3] * 0.01f;

    /* Exponential cutoff mapping 65 Hz .. 7800 Hz for natural liquid sweeps */
    ap.cutoff_hz = 65.0f * mna_fast_exp2f(cut_n * 6.9f);
    ap.resonance = mna_clampf(res_n * 0.96f, 0.05f, 0.96f);
    ap.env_mod   = mna_clampf(env_n, 0.05f, 1.0f);
    ap.decay_ms  = 75.0f + dec_n * dec_n * 950.0f;

    if (!at->is_acid_b) {
        /* Track 2: ACID A presets */
        switch (pr) {
        case MNA_ACIDA_CLASSIC_SAW:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = true;  ap.overdrive = 0.16f; ap.accent_amt = 0.80f; ap.extended_mode = false; break;
        case MNA_ACIDA_HOLLOW_SQR:
            ap.waveform = MNA_ACID_WAVE_SQUARE; ap.filter_18db = true; ap.overdrive = 0.14f; ap.accent_amt = 0.82f; ap.extended_mode = false; break;
        case MNA_ACIDA_DEVIL_OVRDR:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = false; ap.overdrive = 0.72f; ap.accent_amt = 0.92f; ap.extended_mode = true; ap.accent_decay_ms = 240.0f; break;
        case MNA_ACIDA_SQUELCH_24D:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = false; ap.overdrive = 0.34f; ap.accent_amt = 0.90f; ap.extended_mode = false; break;
        case MNA_ACIDA_SUB_ACID:
            ap.waveform = MNA_ACID_WAVE_SQUARE; ap.filter_18db = true; ap.overdrive = 0.22f; ap.accent_amt = 0.68f; ap.extended_mode = false; break;
        default: /* MNA_ACIDA_RAVE_RESO */
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = true;  ap.overdrive = 0.48f; ap.accent_amt = 0.88f; ap.extended_mode = true; ap.filter_tracking = 0.35f; break;
        }
    } else {
        /* Track 3: ACID B presets (counter-acid higher register) */
        switch (pr) {
        case MNA_ACIDB_UPPER_SAW:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = true;  ap.overdrive = 0.18f; ap.accent_amt = 0.78f; ap.extended_mode = false; break;
        case MNA_ACIDB_LIQUID_SQR:
            ap.waveform = MNA_ACID_WAVE_SQUARE; ap.filter_18db = true; ap.overdrive = 0.15f; ap.accent_amt = 0.86f; ap.extended_mode = false; break;
        case MNA_ACIDB_HYPNO_18DB:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = true;  ap.overdrive = 0.26f; ap.accent_amt = 0.82f; ap.extended_mode = true; ap.filter_tracking = 0.45f; break;
        case MNA_ACIDB_SCREAM_DIST:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = false; ap.overdrive = 0.78f; ap.accent_amt = 0.94f; ap.extended_mode = true; break;
        case MNA_ACIDB_SYNC_LEAD:
            ap.waveform = MNA_ACID_WAVE_SAW; ap.filter_18db = true;  ap.overdrive = 0.42f; ap.accent_amt = 0.85f; ap.extended_mode = true; ap.tuning_semi = 0.0f; break;
        default: /* MNA_ACIDB_ACID_STAB */
            ap.waveform = MNA_ACID_WAVE_SQUARE; ap.filter_18db = false; ap.overdrive = 0.36f; ap.accent_amt = 0.90f; ap.extended_mode = false; ap.decay_ms = 65.0f + dec_n * 240.0f; break;
        }
    }
    if (bank == 1u) {
        ap.filter_18db = true;
        ap.overdrive = mna_clampf(ap.overdrive + 0.14f, 0.0f, 0.92f);
        ap.decay_ms *= 1.18f;
    } else if (bank == 2u) {
        ap.filter_18db = false;
        ap.overdrive = mna_clampf(ap.overdrive + 0.28f, 0.0f, 0.98f);
        ap.accent_amt = mna_clampf(ap.accent_amt + 0.08f, 0.0f, 1.0f);
        ap.extended_mode = true;
    }
    mna_acid_set_params(&at->voice, &ap);
}

void mna_acid_track_note_on(mna_acid_track_t *at, uint8_t midi_note, bool accent, bool slide, const mna_track_cfg_t *cfg)
{
    if (!at || !cfg || midi_note == 0u) return;
    mna_acid_track_sync(at, cfg);
    if (!at->is_acid_b) {
        while (midi_note < 28u) midi_note = (uint8_t)(midi_note + 12u);
        while (midi_note > 58u) midi_note = (uint8_t)(midi_note - 12u);
    } else {
        while (midi_note < 45u) midi_note = (uint8_t)(midi_note + 12u);
        while (midi_note > 76u) midi_note = (uint8_t)(midi_note - 12u);
    }
    mna_acid_note_on(&at->voice, midi_note, accent, slide);
}

void mna_acid_track_note_off(mna_acid_track_t *at)
{
    if (!at) return;
    mna_acid_note_off(&at->voice);
}

void mna_acid_track_process(mna_acid_track_t *at, const mna_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!at || !cfg || !out_l || !out_r || frames == 0u) return;
    mna_acid_track_sync(at, cfg);

    if (at->voice.vca_env.stage == MNA_ENV_IDLE && at->voice.meg_env.stage == MNA_ENV_IDLE && !at->voice.gate_active) {
        memset(out_l, 0, frames * sizeof(float));
        if (out_r != out_l) memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t raw_p = cfg->preset % MNA_NUM_PRESETS;
    uint8_t pr    = raw_p % 6u;
    uint8_t bank  = raw_p / 6u;
    bool add_sub = (!at->is_acid_b && (pr == MNA_ACIDA_SUB_ACID || bank == 1u));
    bool sync_bite = (at->is_acid_b && (pr == MNA_ACIDB_SYNC_LEAD || bank == 2u));

    for (uint32_t i = 0u; i < frames; ++i) {
        float s = mna_acid_tick(&at->voice);
        if (add_sub) {
            at->sub_phase += at->voice.osc.phase_inc * 0.5f;
            if (at->sub_phase >= 1.0f) at->sub_phase -= 1.0f;
            s = mna_soft_clip(s * 0.82f + mna_fast_sin_phase(at->sub_phase) * at->voice.vca_env.value * 0.42f);
        } else if (sync_bite) {
            /* Subtle harmonic upper octave bite for SYNC LEAD */
            float p2 = at->voice.osc.phase * 2.0f;
            if (p2 >= 1.0f) p2 -= 1.0f;
            s = mna_soft_clip(s * 0.90f + (2.0f * p2 - 1.0f) * at->voice.vca_env.value * 0.16f);
        }

        if (!at->is_acid_b) {
            /* ACID A: strict mono club bass */
            float m = mna_sanitize(s);
            out_l[i] = m;
            if (out_r != out_l) out_r[i] = m;
        } else {
            /* ACID B: HPF >=145 Hz + subtle ~2.2ms stereo spread (never muddies ACID A!) */
            float hp = mna_sanitize(mna_onepole_hp(&at->hpf_b, s));
            uint8_t rp = (uint8_t)((at->dly_w - 96u) & 127u);
            float d = at->stereo_dly[rp];
            at->stereo_dly[at->dly_w] = hp;
            at->dly_w = (uint8_t)((at->dly_w + 1u) & 127u);
            out_l[i] = hp * 0.88f + d * 0.22f;
            out_r[i] = d  * 0.88f + hp * 0.22f;
        }
    }
}
