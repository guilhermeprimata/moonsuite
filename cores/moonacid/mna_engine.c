/* MOONACID v2.0 — Top-Level Portable Audio Engine (mna_core)
 * Zero platform/HAL includes, zero heap allocation, sample-accurate stepping, block-size invariant! */
#include "mna/engine.h"
#include <string.h>

void mna_project_init_default(mna_project_t *proj)
{
    if (!proj) return;
    memset(proj, 0, sizeof(*proj));
    proj->magic         = MNA_PROJECT_MAGIC;
    proj->version       = MNA_FORMAT_VERSION;
    proj->bpm           = 134u; /* Classic 909 Acid Techno club pulse */
    proj->swing         = 52u;
    proj->chaos         = 35u;
    proj->style         = MNA_STYLE_TECHNO_909;
    proj->root_pc       = 0u;   /* C Minor / Phrygian Acid */
    proj->scale         = MNA_SCALE_MINOR;
    proj->active_scene  = 0u;
    proj->auto_mode     = 0u;
    proj->sidechain     = 42u;
    proj->midi_clk_mode = 0u;   /* Internal clock by default */
    proj->rng_seed      = 0x30390992u;

    static const uint8_t k_def_vol[MNA_NUM_TRACKS] = { 92u, 90u, 80u, 74u };
    static const uint8_t k_def_pr[MNA_NUM_TRACKS]  = {
        MNA_KIT_909_TECHNO, MNA_ACIDA_CLASSIC_SAW, MNA_ACIDB_LIQUID_SQR, MNA_RAVE_STAB
    };
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        proj->tracks[t].preset   = k_def_pr[t];
        mna_preset_defaults(t, k_def_pr[t], proj->tracks[t].p);
        proj->tracks[t].volume   = k_def_vol[t];
        proj->tracks[t].pan      = 0;
        proj->tracks[t].mute     = 0u;
        proj->tracks[t].solo     = 0u;
        proj->tracks[t].length   = 16u;
        proj->tracks[t].chop_mix = 100u; /* Ready for instant 27-key Live CHOP Remix! */
    }

    /* Global FX defaults (clean & punchy on boot; real auto-bypass when mix == 0%) */
    proj->fx.flt_cutoff = 50u;
    proj->fx.flt_res    = 28u;
    proj->fx.flt_tone   = 25u;
    proj->fx.flt_mix    = 0u;  /* Auto-bypass OFF */

    proj->fx.sat_drive  = 32u;
    proj->fx.sat_mode   = 2u;  /* Acid Diode */
    proj->fx.sat_color  = 72u;
    proj->fx.sat_mix    = 14u; /* Subtle club warmth */

    proj->fx.dly_div    = 2u;  /* 3/16 hypnotic acid dub echo */
    proj->fx.dly_fb     = 38u;
    proj->fx.dly_tone   = 58u;
    proj->fx.dly_mix    = 12u; /* Light warehouse space */

    proj->fx.rev_decay  = 48u;
    proj->fx.rev_damp   = 52u;
    proj->fx.rev_size   = 55u;
    proj->fx.rev_mix    = 0u;  /* Auto-bypass OFF until dialed in */

    uint32_t seed = proj->rng_seed;
    mna_gen_full_track(proj, &seed);
    proj->bpm = 134u;
    proj->swing = 52u;
    proj->rng_seed = seed;
}

void mna_engine_init(mna_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    eng->sr  = (sample_rate >= 8000u && sample_rate <= 96000u) ? sample_rate : MNA_DEFAULT_SAMPLE_RATE;
    eng->rng = 0xAC1D2026u;
    eng->midi_rx.active_note[0] = 0xFFu;
    eng->midi_rx.active_note[1] = 0xFFu;

    (void)mna_spsc_init(&eng->cmd_q, eng->cmd_storage, (uint32_t)sizeof(mna_cmd_t), MNA_CMD_QUEUE_CAP);
    mna_project_init_default(&eng->project);
    mna_analyze_harmony(&eng->project, &eng->harmony);

    float sr = (float)eng->sr;
    mna_drums_init(&eng->drums, sr);
    mna_acid_track_init(&eng->acid_a, sr, false);
    mna_acid_track_init(&eng->acid_b, sr, true);
    mna_rave_hi_init(&eng->rave_hi, sr);
    mna_mixer_fx_init(&eng->mixer, sr);
    mna_seq_init(&eng->seq, sr);
    mna_engine_sync_params(eng);
}

void mna_engine_sync_params(mna_engine_t *eng)
{
    if (!eng) return;
    mna_seq_sync_tempo(&eng->seq, &eng->project);
    eng->acid_a.params_synced = false;
    eng->acid_b.params_synced = false;
    mna_acid_track_sync(&eng->acid_a, &eng->project.tracks[MNA_TRK_ACID_A]);
    mna_acid_track_sync(&eng->acid_b, &eng->project.tracks[MNA_TRK_ACID_B]);
}

void mna_engine_midi_panic(mna_engine_t *eng)
{
    if (!eng) return;
    eng->midi_rx.active_note[0] = 0xFFu;
    eng->midi_rx.active_note[1] = 0xFFu;
    mna_acid_track_note_off(&eng->acid_a);
    mna_acid_track_note_off(&eng->acid_b);
    mna_rave_hi_all_notes_off(&eng->rave_hi);
}

void mna_engine_handle_midi_byte(mna_engine_t *eng, uint8_t b)
{
    if (!eng) return;
    mna_midi_rx_t *rx = &eng->midi_rx;

    /* Realtime messages never interrupt running status or SysEx */
    if (b >= 0xF8u) {
        if (b == 0xFAu) {
            mna_seq_start(&eng->seq, &eng->project);
        } else if (b == 0xFCu) {
            mna_seq_stop(&eng->seq, &eng->acid_a, &eng->acid_b, &eng->rave_hi);
        } else if (b == 0xFBu) {
            eng->seq.playing = true;
        }
        return;
    }

    if (b == 0xF0u) {
        rx->in_sysex = true;
        rx->status = 0u;
        rx->d_idx = 0u;
        return;
    }
    if (b == 0xF7u) {
        rx->in_sysex = false;
        return;
    }

    if (b & 0x80u) {
        /* Any channel status byte during SysEx cleanly aborts truncated SysEx! */
        if (rx->in_sysex) {
            rx->in_sysex = false;
            rx->sysex_aborts++;
        }
        rx->status = b;
        rx->d_idx = 0u;
        return;
    }

    if (rx->in_sysex || rx->status < 0x80u) return;

    uint8_t type = rx->status & 0xF0u;
    uint8_t ch   = rx->status & 0x0Fu;

    if (type == 0xC0u || type == 0xD0u) {
        rx->rx_msgs++;
        return;
    }

    if (rx->d_idx == 0u) {
        rx->d0 = b;
        rx->d_idx = 1u;
        return;
    }

    uint8_t d0 = rx->d0;
    uint8_t d1 = b;
    rx->d_idx = 0u;
    rx->rx_msgs++;

    if (type == 0x90u && d1 > 0u) {
        if (ch == 0u) {
            rx->active_note[0] = d0;
            mna_acid_track_note_on(&eng->acid_a, d0, d1 >= 100u, false, &eng->project.tracks[MNA_TRK_ACID_A]);
        } else if (ch == 1u) {
            rx->active_note[1] = d0;
            mna_acid_track_note_on(&eng->acid_b, d0, d1 >= 100u, false, &eng->project.tracks[MNA_TRK_ACID_B]);
        } else if (ch == 2u) {
            mna_rave_hi_note_on(&eng->rave_hi, d0, d1, false, &eng->project.tracks[MNA_TRK_RAVE_HI]);
        } else if (ch == 9u) {
            uint8_t mask = (uint8_t)(1u << (d0 % MNA_NUM_DRUM_VOICES));
            mna_drums_trigger(&eng->drums, mask, d1, 0u, &eng->project.tracks[MNA_TRK_DRUMS]);
        }
    } else if (type == 0x80u || (type == 0x90u && d1 == 0u)) {
        if (ch == 0u && rx->active_note[0] == d0) {
            rx->active_note[0] = 0xFFu;
            mna_acid_track_note_off(&eng->acid_a);
        } else if (ch == 1u && rx->active_note[1] == d0) {
            rx->active_note[1] = 0xFFu;
            mna_acid_track_note_off(&eng->acid_b);
        } else if (ch == 2u) {
            mna_rave_hi_all_notes_off(&eng->rave_hi);
        }
    } else if (type == 0xB0u) {
        if (d0 == 120u || d0 == 123u) {
            mna_engine_midi_panic(eng);
        } else if (d0 == 74u) {
            uint8_t trk = (ch == 1u) ? MNA_TRK_ACID_B : MNA_TRK_ACID_A;
            eng->project.tracks[trk].p[0] = (uint8_t)(((uint32_t)d1 * 100u) / 127u);
        } else if (d0 == 71u) {
            uint8_t trk = (ch == 1u) ? MNA_TRK_ACID_B : MNA_TRK_ACID_A;
            eng->project.tracks[trk].p[1] = (uint8_t)(((uint32_t)d1 * 100u) / 127u);
        }
    }
}

static void drain_commands(mna_engine_t *eng)
{
    mna_cmd_t cmd;
    while (mna_spsc_pop(&eng->cmd_q, &cmd)) {
        switch (cmd.type) {
        case MNA_CMD_PLAY_TOGGLE:
            if (eng->seq.playing) mna_seq_stop(&eng->seq, &eng->acid_a, &eng->acid_b, &eng->rave_hi);
            else mna_seq_start(&eng->seq, &eng->project);
            break;
        case MNA_CMD_SEQ_START:
            mna_seq_start(&eng->seq, &eng->project);
            break;
        case MNA_CMD_SEQ_STOP:
            mna_seq_stop(&eng->seq, &eng->acid_a, &eng->acid_b, &eng->rave_hi);
            break;
        case MNA_CMD_SYNC_PROJECT:
            mna_engine_sync_params(eng);
            break;
        case MNA_CMD_NOTE_ON: {
            uint8_t trk = cmd.a % MNA_NUM_TRACKS;
            uint8_t note = cmd.b;
            uint8_t vel  = cmd.c ? cmd.c : 104u;
            if (trk == MNA_TRK_DRUMS) {
                uint8_t mask = (uint8_t)(1u << (note % MNA_NUM_DRUM_VOICES));
                mna_drums_trigger(&eng->drums, mask, vel, 0u, &eng->project.tracks[MNA_TRK_DRUMS]);
            } else if (trk == MNA_TRK_ACID_A) {
                mna_acid_track_note_on(&eng->acid_a, note, vel >= 108u, false, &eng->project.tracks[MNA_TRK_ACID_A]);
            } else if (trk == MNA_TRK_ACID_B) {
                mna_acid_track_note_on(&eng->acid_b, note, vel >= 108u, false, &eng->project.tracks[MNA_TRK_ACID_B]);
            } else {
                mna_rave_hi_note_on(&eng->rave_hi, note, vel, false, &eng->project.tracks[MNA_TRK_RAVE_HI]);
            }
            break;
        }
        case MNA_CMD_NOTE_OFF: {
            uint8_t trk = cmd.a % MNA_NUM_TRACKS;
            if (trk == MNA_TRK_ACID_A) mna_acid_track_note_off(&eng->acid_a);
            else if (trk == MNA_TRK_ACID_B) mna_acid_track_note_off(&eng->acid_b);
            else if (trk == MNA_TRK_RAVE_HI) mna_rave_hi_all_notes_off(&eng->rave_hi);
            break;
        }
        case MNA_CMD_PANIC:
            mna_engine_midi_panic(eng);
            break;
        case MNA_CMD_MIDI_BYTE:
            mna_engine_handle_midi_byte(eng, cmd.a);
            break;
        case MNA_CMD_CHOP_KEYS:
            mna_chop_set_keys(&eng->mixer.chop, (uint32_t)cmd.i32, cmd.a, cmd.b);
            break;
        default:
            break;
        }
    }
}

void mna_engine_process(mna_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;
    drain_commands(eng);

    /* Sample-accurate sub-block processing (strict 64/128/256 block-size invariance!) */
    uint32_t done = 0u;
    while (done < frames) {
        uint32_t chunk = frames - done;
        if (chunk > 64u) chunk = 64u; /* fixed 64-frame DSP grain guarantees identical results across 64/128/256! */

        uint32_t sub = chunk;
        if (eng->seq.playing) {
            /* Split sub-block at next step or MIDI clock edge */
            uint32_t rem_step = (eng->seq.sample_in_step == 0u) ? 1u
                              : ((eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                                 ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u);
            if (eng->seq.sample_in_step == 0u) {
                /* Fire step at sample 0, then advance remaining samples of sub-block */
                mna_seq_tick_sample(&eng->seq, &eng->project, &eng->drums,
                                    &eng->acid_a, &eng->acid_b, &eng->rave_hi, &eng->rng);
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (sub > rem + 1u) sub = rem + 1u;
                for (uint32_t k = 1u; k < sub; ++k) {
                    mna_seq_tick_sample(&eng->seq, &eng->project, &eng->drums,
                                        &eng->acid_a, &eng->acid_b, &eng->rave_hi, &eng->rng);
                }
            } else {
                if (sub > rem_step) sub = rem_step;
                for (uint32_t k = 0u; k < sub; ++k) {
                    mna_seq_tick_sample(&eng->seq, &eng->project, &eng->drums,
                                        &eng->acid_a, &eng->acid_b, &eng->rave_hi, &eng->rng);
                }
            }
        }

        mna_drums_process(&eng->drums, &eng->project.tracks[MNA_TRK_DRUMS],
                          eng->buf_l[MNA_TRK_DRUMS], eng->buf_r[MNA_TRK_DRUMS], sub);
        mna_acid_track_process(&eng->acid_a, &eng->project.tracks[MNA_TRK_ACID_A],
                               eng->buf_l[MNA_TRK_ACID_A], eng->buf_l[MNA_TRK_ACID_A], sub);
        mna_acid_track_process(&eng->acid_b, &eng->project.tracks[MNA_TRK_ACID_B],
                               eng->buf_l[MNA_TRK_ACID_B], eng->buf_r[MNA_TRK_ACID_B], sub);
        mna_rave_hi_process(&eng->rave_hi, &eng->project.tracks[MNA_TRK_RAVE_HI],
                            eng->buf_l[MNA_TRK_RAVE_HI], eng->buf_r[MNA_TRK_RAVE_HI], sub);

        const float *in_l[MNA_NUM_TRACKS] = {
            eng->buf_l[MNA_TRK_DRUMS],  eng->buf_l[MNA_TRK_ACID_A],
            eng->buf_l[MNA_TRK_ACID_B], eng->buf_l[MNA_TRK_RAVE_HI]
        };
        const float *in_r[MNA_NUM_TRACKS] = {
            eng->buf_r[MNA_TRK_DRUMS],  eng->buf_l[MNA_TRK_ACID_A], /* strict mono ACID A */
            eng->buf_r[MNA_TRK_ACID_B], eng->buf_r[MNA_TRK_RAVE_HI]
        };

        mna_mixer_fx_process(&eng->mixer, &eng->project, in_l, in_r,
                             eng->drums.kick_env_out, &out_lr[done * 2u], sub);
        done += sub;
    }
}

bool mna_engine_post_cmd(mna_engine_t *eng, const mna_cmd_t *cmd)
{
    if (!eng || !cmd) return false;
    return mna_spsc_push(&eng->cmd_q, cmd);
}

bool mna_engine_post_play_toggle(mna_engine_t *eng)
{
    mna_cmd_t cmd = { .type = MNA_CMD_PLAY_TOGGLE };
    return mna_engine_post_cmd(eng, &cmd);
}

bool mna_engine_post_note(mna_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on)
{
    mna_cmd_t cmd = { .type = (uint8_t)(on ? MNA_CMD_NOTE_ON : MNA_CMD_NOTE_OFF),
                      .a = track_id, .b = midi_note, .c = vel };
    return mna_engine_post_cmd(eng, &cmd);
}

bool mna_engine_post_midi_byte(mna_engine_t *eng, uint8_t byte)
{
    mna_cmd_t cmd = { .type = MNA_CMD_MIDI_BYTE, .a = byte };
    return mna_engine_post_cmd(eng, &cmd);
}

bool mna_engine_post_midi_panic(mna_engine_t *eng)
{
    mna_cmd_t cmd = { .type = MNA_CMD_PANIC };
    return mna_engine_post_cmd(eng, &cmd);
}

bool mna_engine_post_chop_keys(mna_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    mna_cmd_t cmd = { .type = MNA_CMD_CHOP_KEYS, .a = white_idx, .b = black_idx, .i32 = (int32_t)key_mask };
    return mna_engine_post_cmd(eng, &cmd);
}

size_t mna_engine_pop_midi_tx(mna_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && eng->seq.midi_tx_r != eng->seq.midi_tx_w) {
        dst[n++] = eng->seq.midi_tx_buf[eng->seq.midi_tx_r];
        eng->seq.midi_tx_r = (uint8_t)((eng->seq.midi_tx_r + 1u) & 63u);
    }
    return n;
}
