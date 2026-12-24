/* MoonDrum Sequencer — exact 24 MHz integer clock, polymetry, triplets/scales,
 * swing 50..75%, A/B/A->B, FILL, Song Chain, Note Repeat, Step Repeat,
 * and Phase-Locked Rhythmic Slicer/Scatter. */
#include "md/engine.h"
#include <string.h>

static inline uint32_t seq_rng(md_seq_state_t *s)
{
    uint32_t x = s->rng ? s->rng : 0x5EED8089u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    s->rng = x;
    return x;
}

void md_automix_init(md_automix_t *am)
{
    if (!am) return;
    memset(am, 0, sizeof(*am));
    am->phase = MD_AMIX_GROOVE;
}

const char *md_automix_phase_short(md_automix_phase_t phase)
{
    switch (phase) {
    case MD_AMIX_GROOVE: return "GRV";
    case MD_AMIX_LIFT:   return "LFT";
    case MD_AMIX_BREAK:  return "BRK";
    case MD_AMIX_HOOK:   return "HOK";
    case MD_AMIX_FILL:   return "FIL";
    default:             return "AUT";
    }
}

static uint8_t clamp_u8_am(int v, int lo, int hi)
{
    if (v < lo) return (uint8_t)lo;
    if (v > hi) return (uint8_t)hi;
    return (uint8_t)v;
}

static int8_t clamp_i8_am(int v, int lo, int hi)
{
    if (v < lo) return (int8_t)lo;
    if (v > hi) return (int8_t)hi;
    return (int8_t)v;
}

void md_automix_set_active(md_engine_t *eng, bool on)
{
    if (!eng) return;
    md_automix_t *am = &eng->seq.automix;
    md_project_t *proj = &eng->project;

    if (on) {
        if (!am->active) {
            am->saved_pat_idx      = proj->active_pattern % MD_MAX_PATTERNS;
            am->orig_mute_mask     = proj->mute_mask;
            am->orig_filter_mode   = proj->fx.filter_mode;
            am->orig_filter_cutoff = proj->fx.filter_cutoff;
            am->orig_filter_reso   = proj->fx.filter_reso;
            am->orig_filter_mix    = proj->fx.filter_mix;
            am->orig_master_drive  = proj->fx.master_drive;
            am->orig_sat_mix       = proj->fx.sat_mix;
            am->orig_wave_attack   = proj->fx.wave_attack;
            for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
                am->orig_warm[t]  = proj->voices[t].warm;
                am->orig_tune[t]  = proj->voices[t].tune;
                am->orig_level[t] = proj->voices[t].level;
                am->target_level[t] = (proj->voices[t].level >= 55u) ? proj->voices[t].level : 80u;
            }
            am->orig_part_a  = proj->patterns[am->saved_pat_idx].parts[0];
            am->has_snapshot = true;
            am->bar          = 0u;
            am->step_in_bar  = 0u;
            am->phase        = MD_AMIX_GROOVE;
            am->roll_fill_active = false;
            am->active       = true;
        }
        proj->auto_mix = 1u;
    } else {
        if (am->active && am->has_snapshot) {
            proj->mute_mask        = am->orig_mute_mask;
            proj->fx.filter_mode   = am->orig_filter_mode;
            proj->fx.filter_cutoff = am->orig_filter_cutoff;
            proj->fx.filter_reso   = am->orig_filter_reso;
            proj->fx.filter_mix    = am->orig_filter_mix;
            proj->fx.master_drive  = am->orig_master_drive;
            proj->fx.sat_mix       = am->orig_sat_mix;
            proj->fx.wave_attack   = am->orig_wave_attack;
            for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
                proj->voices[t].warm  = am->orig_warm[t];
                proj->voices[t].tune  = am->orig_tune[t];
                proj->voices[t].level = am->target_level[t];
            }
            proj->patterns[am->saved_pat_idx % MD_MAX_PATTERNS].parts[0] = am->orig_part_a;
        }
        am->active           = false;
        am->roll_fill_active = false;
        am->has_snapshot     = false;
        am->bar              = 0u;
        am->phase            = MD_AMIX_GROOVE;
        proj->auto_mix       = 0u;
    }
}

void md_automix_on_bar(md_engine_t *eng)
{
    if (!eng) return;
    md_automix_t *am = &eng->seq.automix;
    md_project_t *proj = &eng->project;
    if (!am->active || !proj->auto_mix || !am->has_snapshot) return;

    am->bar = (uint8_t)((am->bar + 1u) & 15u);
    uint8_t bar = am->bar;
    uint8_t chaos = proj->chaos;
    uint32_t rv = seq_rng(&eng->seq);

    /* Restore base FX & mutes cleanly before applying this bar's arrangement state */
    proj->mute_mask        = am->orig_mute_mask;
    proj->fx.filter_mode   = am->orig_filter_mode;
    proj->fx.filter_cutoff = am->orig_filter_cutoff;
    proj->fx.filter_reso   = am->orig_filter_reso;
    proj->fx.filter_mix    = am->orig_filter_mix;
    proj->fx.master_drive  = am->orig_master_drive;
    proj->fx.sat_mix       = am->orig_sat_mix;
    proj->fx.wave_attack   = am->orig_wave_attack;
    am->roll_fill_active   = false;

    if (bar < 4u) {
        /* BARS 0..3: GROOVE (starts from original drum pattern; bar 3 adds snare/clap roll fill!) */
        am->phase = MD_AMIX_GROOVE;
        if (bar == 0u) {
            /* Clean loop return: restore exact original Part A + original voice params */
            proj->patterns[am->saved_pat_idx % MD_MAX_PATTERNS].parts[0] = am->orig_part_a;
            for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
                proj->voices[t].warm  = am->orig_warm[t];
                proj->voices[t].tune  = am->orig_tune[t];
                proj->voices[t].level = am->target_level[t];
            }
        }
    } else if (bar < 8u) {
        /* BARS 4..7: LIFT (Ride/Open-Hat energy lift + subtle CAOS warmth morph; bar 7 build roll) */
        am->phase = MD_AMIX_LIFT;
        proj->voices[MD_TRK_OH].level = clamp_u8_am((int)am->orig_level[MD_TRK_OH] + 10, 0, 100);
        proj->voices[MD_TRK_CY].level = clamp_u8_am((int)am->orig_level[MD_TRK_CY] + 12, 0, 100);
        if (chaos >= 20u) {
            int w_boost = (int)(chaos / 5u);
            proj->voices[MD_TRK_SD].warm = clamp_u8_am((int)am->orig_warm[MD_TRK_SD] + w_boost, 0, 100);
            proj->voices[MD_TRK_CH].warm = clamp_u8_am((int)am->orig_warm[MD_TRK_CH] + w_boost / 2, 0, 100);
        }
    } else if (bar < 10u) {
        /* BARS 8..9: PERCUSSIVE KICK-OUT BREAKDOWN (mute Kick so Hats/Ride/Rim groove!)
         * Bar 9 adds smooth DJ HPF tension sweep before the Bar 10 Kick slam! */
        am->phase = MD_AMIX_BREAK;
        proj->mute_mask = (uint16_t)(am->orig_mute_mask | (1u << MD_TRK_BD));
        proj->voices[MD_TRK_CH].level = clamp_u8_am((int)am->orig_level[MD_TRK_CH] + 8, 0, 100);
        proj->voices[MD_TRK_RS].level = clamp_u8_am((int)am->orig_level[MD_TRK_RS] + 10, 0, 100);
        if (bar == 9u) {
            proj->fx.filter_mode   = 2u; /* HPF */
            proj->fx.filter_mix    = 88u;
            proj->fx.filter_reso   = clamp_u8_am(32 + (int)(chaos / 4u), 24, 62);
            proj->fx.filter_cutoff = 24u;
        }
    } else if (bar < 14u) {
        /* BARS 10..13: HOOK / KICK SLAM DROP! Kick returns hard + Ride/OH lift + CAOS morphs */
        am->phase = MD_AMIX_HOOK;
        proj->mute_mask = (uint16_t)(am->orig_mute_mask & ~(uint16_t)(1u << MD_TRK_BD));
        proj->voices[MD_TRK_OH].level = clamp_u8_am((int)am->orig_level[MD_TRK_OH] + 14, 0, 100);
        proj->voices[MD_TRK_CY].level = clamp_u8_am((int)am->orig_level[MD_TRK_CY] + 16, 0, 100);
        proj->fx.wave_attack  = clamp_i8_am((int)am->orig_wave_attack + 8 + (int)(chaos / 10u), -50, 50);
        proj->fx.master_drive = clamp_u8_am((int)am->orig_master_drive + 6 + (int)(chaos / 8u), 0, 90);
        proj->fx.sat_mix      = (am->orig_sat_mix > 0u) ? am->orig_sat_mix : 65u;

        /* Subtle CAOS-scaled warmth & percussion pitch morphs (never detunes Kick!) */
        if (chaos >= 30u) {
            int max_st = (chaos >= 75u) ? 2 : 1;
            int d_hat = ((int)(rv & 3u) % (max_st * 2 + 1)) - max_st;
            int d_rim = ((int)((rv >> 3) & 3u) % (max_st * 2 + 1)) - max_st;
            proj->voices[MD_TRK_CH].tune = clamp_i8_am((int)am->orig_tune[MD_TRK_CH] + d_hat, -24, 24);
            proj->voices[MD_TRK_RS].tune = clamp_i8_am((int)am->orig_tune[MD_TRK_RS] + d_rim, -24, 24);
            proj->voices[MD_TRK_BD].warm = clamp_u8_am((int)am->orig_warm[MD_TRK_BD] + (int)(chaos / 6u), 0, 100);
        }

        /* Subtle CAOS-scaled pattern variation on bar 12 (ghost snare / hat spice, restored on bar 0/OFF) */
        if (bar == 12u && chaos >= 40u) {
            md_part_t *pa = &proj->patterns[am->saved_pat_idx % MD_MAX_PATTERNS].parts[0];
            uint8_t len = (pa->steps >= 4u && pa->steps <= MD_MAX_STEPS) ? pa->steps : 16u;
            uint8_t s_ghost = (uint8_t)((len - 1u) % len);
            if (md_step_vel(pa->grid[MD_TRK_SD][s_ghost]) == 0u) {
                pa->grid[MD_TRK_SD][s_ghost] = md_make_step(74u, MD_STEP_SEND_REV, 1u, 100u, 0u);
            }
            if (chaos >= 65u) {
                uint8_t s_hat = (uint8_t)((len > 6u ? 6u : (len - 1u)) % len);
                pa->grid[MD_TRK_CH][s_hat] = md_make_step(96u, 0u, 2u, 100u, 0u);
            }
        }
    } else {
        /* BARS 14..15: FILL / TURNAROUND */
        am->phase = MD_AMIX_FILL;
        proj->voices[MD_TRK_OH].level = clamp_u8_am((int)am->orig_level[MD_TRK_OH] + 10, 0, 100);
        if (bar == 15u) {
            proj->fx.wave_attack = clamp_i8_am((int)am->orig_wave_attack + 12, -50, 50);
        }
    }

    /* Smoothly swell any manually lowered unmuted drum channel back up to target mix level */
    for (uint8_t t = 0u; t < MD_NUM_TRACKS; ++t) {
        if ((proj->mute_mask & (1u << t)) == 0u && proj->voices[t].level < am->target_level[t]) {
            uint8_t next_lv = (uint8_t)(proj->voices[t].level + 20u);
            proj->voices[t].level = (next_lv > am->target_level[t]) ? am->target_level[t] : next_lv;
        }
    }
}

void md_automix_on_step(md_engine_t *eng, uint8_t step_in_bar)
{
    if (!eng) return;
    md_automix_t *am = &eng->seq.automix;
    md_project_t *proj = &eng->project;
    if (!am->active || !proj->auto_mix) return;

    am->step_in_bar = step_in_bar & 15u;
    uint8_t bar = am->bar;

    /* Bar 9 (2nd bar of BREAK): smooth DJ HPF tension sweep 24% -> 78% before Bar 10 Kick slam */
    if (bar == 9u) {
        proj->fx.filter_mode   = 2u;
        proj->fx.filter_mix    = 88u;
        proj->fx.filter_cutoff = clamp_u8_am(24 + ((int)step_in_bar * 54) / 15, 20, 82);
    }

    /* Bar 15 last 4 steps: brief turnaround DJ HPF lift */
    if (bar == 15u && step_in_bar >= 12u) {
        proj->fx.filter_mode   = 2u;
        proj->fx.filter_mix    = 75u;
        proj->fx.filter_cutoff = clamp_u8_am(26 + ((int)(step_in_bar - 12u) * 14), 24, 72);
    }

    /* Authentic Snare/Clap Roll Fills on last 4 steps of Bars 3, 7, 15 (and Bar 9 steps 14..15) */
    bool is_fill_window = ((bar == 3u || bar == 7u || bar == 15u) && step_in_bar >= 12u)
                       || (bar == 9u && step_in_bar >= 14u);
    am->roll_fill_active = is_fill_window;
    if (is_fill_window) {
        uint8_t vel = clamp_u8_am(78 + (int)(step_in_bar - 12u) * 14, 72, 126);
        uint8_t fl  = (step_in_bar == 15u) ? (MD_STEP_ACCENT | MD_STEP_SEND_REV) : MD_STEP_SEND_REV;
        md_voice_trigger(eng, MD_TRK_SD, vel, fl);
        if (step_in_bar >= 14u) {
            md_voice_trigger(eng, MD_TRK_CP, clamp_u8_am((int)vel - 10, 64, 120), MD_STEP_SEND_REV);
        }
    }
    /* Ride/Crash accent on Bar 10 beat 1 (the Kick Slam drop!) */
    if (bar == 10u && step_in_bar == 0u) {
        md_voice_trigger(eng, MD_TRK_CB, 112u, MD_STEP_ACCENT | MD_STEP_SEND_REV);
    }
}

void md_seq_init(md_seq_state_t *s)
{
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->rng = 0x5EED8089u;
    s->note_repeat_div = 4u;
    s->step_repeat_len = 2u;
    s->scatter_env = 1.0f;
    md_automix_init(&s->automix);
}

void md_seq_start(md_engine_t *eng)
{
    if (!eng) return;
    md_seq_state_t *s = &eng->seq;
    s->step = 0u;
    s->sub = 0u;
    s->phase = 0u;
    s->parity = 0u;
    s->count = 0u;
    s->loop_count = 0u;
    s->next_pulse = 1u;
    s->scatter_env = 1.0f;
    s->quantized_resume_armed = false;
    s->part = (eng->project.part_mode == MD_PART_B) ? 1u : 0u;
    if (eng->project.song_mode && eng->project.song_len > 0u) {
        s->song_pos = 0u;
        eng->project.active_pattern = eng->project.song[0].pattern % MD_MAX_PATTERNS;
        eng->project.part_mode = eng->project.song[0].part_mode % 3u;
        s->part = (eng->project.part_mode == MD_PART_B) ? 1u : 0u;
        s->song_rep_left = eng->project.song[0].repeats ? eng->project.song[0].repeats : 1u;
    }
    s->running = true;
}

void md_seq_stop(md_engine_t *eng)
{
    if (!eng) return;
    eng->seq.running = false;
    eng->seq.scatter_held = false;
    eng->seq.scatter_env = 1.0f;
    eng->seq.note_repeat_held = false;
    eng->seq.step_repeat_held = false;
}

/* Compute exact 24 MHz reference period for one step under scale & swing */
static uint32_t compute_step_period(uint8_t scale, uint8_t swing, uint8_t parity)
{
    uint32_t sw = (swing < 50u) ? 50u : (swing > 75u ? 75u : swing);
    /* Base 1/16 note: 7,200,000 * sw (pair sums to 720,000,000 = 2 * 360M ticks) */
    uint32_t base = 7200000u;
    if (scale == MD_SCALE_1_8T)  base = 9600000u;  /* 8th triplet = 4/3 of 16th */
    else if (scale == MD_SCALE_1_16T) base = 4800000u; /* 16th triplet = 2/3 of 16th */
    else if (scale == MD_SCALE_1_32)  base = 3600000u; /* 32nd = 1/2 of 16th */
    return base * (parity ? (100u - sw) : sw);
}

static bool eval_scatter_gate(uint8_t sc_type, uint32_t step_idx, uint8_t sub, uint8_t depth)
{
    if (depth < 10u) return true;
    switch (sc_type & 7u) {
    case 0: /* 16th stutter gate */
        return (sub < 4u) || (depth < 50u);
    case 1: /* Syncopated chopper */
        return ((step_idx & 3u) != 2u) ? (sub < 5u) : (sub >= 4u);
    case 2: /* Trance/club gate */
        return (sub < 3u) || ((step_idx & 1u) && sub >= 4u && sub < 7u);
    case 3: /* Rapid 32nd slice */
        return (sub & 1u) == 0u;
    case 4: /* Offbeat accent pump */
        return (step_idx & 1u) ? true : (sub < 3u);
    case 5: /* Half-bar stutter */
        return (step_idx & 2u) ? (sub < 4u) : true;
    case 6: /* Breakbeat roll slice */
        return (sub < 2u) || (sub == 4u || sub == 5u);
    default: /* Reverse-feel stutter */
        return (sub >= 2u && sub <= 6u);
    }
}

static void fire_sub_pulse(md_engine_t *eng)
{
    md_seq_state_t *s = &eng->seq;
    const md_project_t *proj = &eng->project;
    uint8_t pat_idx = proj->active_pattern % MD_MAX_PATTERNS;
    /* Momentary FILL plays Part B (variation) cleanly while held, returning to exact phase on release */
    uint8_t play_part = s->fill_held ? 1u : (s->part & 1u);
    const md_part_t *pt = &proj->patterns[pat_idx].parts[play_part];

    if (s->sub == 0u) {
        s->period = compute_step_period(pt->scale, proj->swing, s->parity);
        s->sub_thresh = (s->period >> 3);
        s->count++;
        if (proj->auto_mix && s->automix.active) {
            uint32_t step0 = s->count - 1u;
            if (step0 > 0u && (step0 & 15u) == 0u) {
                md_automix_on_bar(eng);
            }
            md_automix_on_step(eng, (uint8_t)(step0 & 15u));
        }
    }
    /* Re-fetch active part in case Auto-Mix updated pattern or filter */
    pt = &proj->patterns[pat_idx].parts[play_part];

    /* Effective step index: Step Repeat loops a short slice locally while s->count keeps master phase! */
    uint32_t master_step_0 = s->count - 1u;
    uint32_t eff_step = master_step_0;
    if (s->step_repeat_held && s->step_repeat_len > 0u) {
        uint8_t rlen = s->step_repeat_len;
        eff_step = s->step_repeat_anchor + (master_step_0 % rlen);
    }

    /* Synchronized Rhythmic Scatter may locally permute step order without touching s->count! */
    uint8_t sc_extra_ratchet = 1u;
    if (s->scatter_held && proj->fx.scatter_depth >= 20u) {
        uint8_t stype = proj->fx.scatter_type & 7u;
        if (stype == 0u || stype == 5u) {
            /* Repeat current 2-step / 4-step beat cell */
            uint32_t cell = (stype == 0u) ? 2u : 4u;
            eff_step = (master_step_0 & ~(cell - 1u)) + ((master_step_0 * 3u) & (cell - 1u));
        } else if (stype == 6u || stype == 7u) {
            /* Reverse local 4-step phrase */
            uint32_t base = master_step_0 & ~3u;
            eff_step = base + (3u - (master_step_0 & 3u));
        }
        if (proj->fx.scatter_depth >= 70u && (master_step_0 & 3u) == 3u) {
            sc_extra_ratchet = 2u;
        }
    }

    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
        /* Note Repeat overrides selected voice with quantized 1/2/4/8 subdivisions */
        if (s->note_repeat_held && i == s->note_repeat_track) {
            uint8_t div = s->note_repeat_div;
            if (div != 1u && div != 2u && div != 4u && div != 8u) div = 4u;
            if ((s->sub % (8u / div)) == 0u) {
                md_voice_trigger(eng, i, 118u, MD_STEP_ACCENT);
            }
            continue;
        }

        uint8_t tlen = pt->track_len[i];
        if (tlen < 1u || tlen > MD_MAX_STEPS) tlen = 16u;
        uint8_t st_idx = (uint8_t)(eff_step % tlen);
        md_step_t st = pt->grid[i][st_idx];
        uint8_t vel = md_step_vel(st);
        if (vel == 0u) continue;

        uint8_t r = md_step_ratchet(st);
        if (sc_extra_ratchet > r) r = sc_extra_ratchet;
        if ((s->sub % (8u / r)) != 0u) continue;

        /* Step conditions & probability evaluated on first sub of the step */
        uint8_t cond = md_step_cond(st);
        if (cond == 1u && (s->loop_count & 1u) != 0u) continue; /* 1:2 */
        if (cond == 2u && (s->loop_count & 1u) == 0u) continue; /* 2:2 */
        if (cond == 3u && !s->fill_held) continue;              /* FILL */

        uint8_t prob = md_step_prob(st);
        if (prob < 100u && (seq_rng(s) % 100u) >= prob) continue;

        /* FILL adds energetic snare/tom ghost boost on last 4 steps if BD/SD active */
        uint8_t flags = (uint8_t)(st.vel_flags & 0xF0u);
        md_voice_trigger(eng, i, vel, flags);
    }
}

void md_seq_tick_sample(md_engine_t *eng)
{
    md_seq_state_t *s = &eng->seq;

    /* Smooth scatter audio gate envelope (always returns smoothly to 1.0 when released) */
    if (s->scatter_held && s->running && eng->project.fx.scatter_depth >= 10u) {
        bool open = eval_scatter_gate(eng->project.fx.scatter_type, s->count, s->sub, eng->project.fx.scatter_depth);
        float depth = (float)eng->project.fx.scatter_depth * 0.01f;
        float sc_tgt = open ? 1.0f : (1.0f - depth * 0.85f);
        s->scatter_env += 0.02f * (sc_tgt - s->scatter_env);
    } else if (s->scatter_env < 0.9995f) {
        s->scatter_env += 0.02f * (1.0f - s->scatter_env);
        if (s->scatter_env >= 0.9995f) s->scatter_env = 1.0f;
    }

    if (!s->running) return;

    if (s->next_pulse) {
        s->next_pulse = 0u;
        fire_sub_pulse(eng);
    }

    /* External clock mode (midi_clock_mode >= 2): phase driven by incoming 0xF8 pulses */
    if (eng->project.midi_clock_mode >= 2u) return;

    uint32_t bpm = eng->project.bpm;
    if (bpm < 30u) bpm = 30u;
    if (bpm > 300u) bpm = 300u;

    /* Exact 24 MHz reference clock scaled by BPM: remaining phase survives every boundary */
    s->phase += MD_NATIVE_RATE_DIV * bpm;
    if (s->period == 0u) {
        s->period = compute_step_period(MD_SCALE_1_16, eng->project.swing, s->parity);
        s->sub_thresh = (s->period >> 3) * (uint32_t)(s->sub + 1u);
    }

    if (s->phase >= s->sub_thresh) {
        s->next_pulse = 1u;
        if (++s->sub >= 8u) {
            s->sub = 0u;
            s->phase -= s->period;
            s->parity ^= 1u;
            s->sub_thresh = s->period >> 3;

            uint8_t pat_idx = eng->project.active_pattern % MD_MAX_PATTERNS;
            uint8_t len = eng->project.patterns[pat_idx].parts[s->part & 1u].steps;
            if (len < 1u || len > MD_MAX_STEPS) len = 16u;

            if (++s->step >= len) {
                s->step = 0u;
                s->loop_count++;
                if (s->quantized_resume_armed) {
                    s->quantized_resume_armed = false;
                    eng->project.mute_mask = 0u;
                    eng->project.solo_mask = 0u;
                }
                if (eng->project.part_mode == MD_PART_AB) {
                    s->part ^= 1u;
                } else {
                    s->part = (eng->project.part_mode == MD_PART_B) ? 1u : 0u;
                }
                if (eng->project.song_mode && eng->project.song_len > 0u && s->part == 0u) {
                    if (s->song_rep_left > 1u) {
                        s->song_rep_left--;
                    } else {
                        s->song_pos = (uint8_t)((s->song_pos + 1u) % eng->project.song_len);
                        eng->project.active_pattern = eng->project.song[s->song_pos].pattern % MD_MAX_PATTERNS;
                        eng->project.part_mode = eng->project.song[s->song_pos].part_mode % 3u;
                        s->part = (eng->project.part_mode == MD_PART_B) ? 1u : 0u;
                        s->song_rep_left = eng->project.song[s->song_pos].repeats ? eng->project.song[s->song_pos].repeats : 1u;
                    }
                }
            }
        } else {
            s->sub_thresh = (s->period >> 3) * (uint32_t)(s->sub + 1u);
        }
    }
}
