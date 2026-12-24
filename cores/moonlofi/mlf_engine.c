/* MOONLOFI v2.0 Top-Level Portable Audio Engine (mlf_core) */
#include "mlf/engine.h"
#include <string.h>

void mlf_project_init_default(mlf_project_t *proj)
{
    if (!proj) return;
    memset(proj, 0, sizeof(*proj));
    proj->magic        = MLF_PROJECT_MAGIC;
    proj->version      = MLF_FORMAT_VERSION;
    proj->bpm          = 78u; /* Cozy Rainy Midnight Lo-Fi pocket */
    proj->swing        = 61u; /* Laid-back Dilla swing */
    proj->chaos        = 32u; /* Warm musical sweet spot */
    proj->style        = MLF_STYLE_RAINY_LOFI;
    proj->root_pc      = 0u;  /* C Major / A Minor cozy jazz */
    proj->scale        = MLF_SCALE_MAJOR;
    proj->active_scene = 0u;
    proj->auto_mode    = 0u;
    proj->sidechain    = 44u; /* Warm Kick -> Bass breathing */
    proj->rng_seed     = 0x10F12026u;

    static const uint8_t k_def_vol[MLF_NUM_TRACKS] = { 88u, 86u, 80u, 72u };
    static const uint8_t k_def_pr[MLF_NUM_TRACKS]  = {
        MLF_KIT_RAINY_ROOM, MLF_BASS_TAPE_SUB, MLF_CHORD_DUSTY_TINE, MLF_LEAD_TAPE_FLUTE
    };
    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        proj->tracks[t].preset   = k_def_pr[t];
        mlf_preset_defaults(t, k_def_pr[t], proj->tracks[t].p);
        proj->tracks[t].volume   = k_def_vol[t];
        proj->tracks[t].pan      = 0;
        proj->tracks[t].mute     = 0u;
        proj->tracks[t].solo     = 0u;
        proj->tracks[t].length   = 16u;
        proj->tracks[t].chop_mix = 100u; /* Ready for instant 27-key live CHOP remix */
    }

    /* Global FX defaults: cozy cassette warmth + light midnight room; Filter/Delay auto-bypassed at 0% */
    proj->fx.flt_cutoff = 50u;
    proj->fx.flt_res    = 20u;
    proj->fx.flt_tone   = 24u;
    proj->fx.flt_mix    = 0u;   /* Auto-bypass OFF */

    proj->fx.sat_drive  = 38u;
    proj->fx.sat_mode   = 2u;   /* Vinyl warmth */
    proj->fx.sat_color  = 58u;
    proj->fx.sat_mix    = 24u;  /* Cozy tape/vinyl color */

    proj->fx.dly_div    = 1u;   /* 1/8 note */
    proj->fx.dly_fb     = 34u;
    proj->fx.dly_tone   = 48u;
    proj->fx.dly_mix    = 0u;   /* Auto-bypass OFF until dialed in */

    proj->fx.rev_decay  = 52u;
    proj->fx.rev_damp   = 62u;
    proj->fx.rev_size   = 54u;
    proj->fx.rev_mix    = 20u;  /* Warm cozy midnight room */

    uint32_t seed = proj->rng_seed;
    mlf_gen_full_beat(proj, &seed);
    proj->bpm = 78u;
    proj->swing = 61u;
    proj->rng_seed = seed;
}

void mlf_engine_init(mlf_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    eng->sr = (sample_rate >= 8000u && sample_rate <= 96000u) ? sample_rate : MLF_DEFAULT_SAMPLE_RATE;
    eng->rng = 0x10F17777u;

    mlf_spsc_init(&eng->cmd_q);
    mlf_project_init_default(&eng->project);
    mlf_analyze_harmony(&eng->project, &eng->harmony);

    float sr = (float)eng->sr;
    mlf_drums_init(&eng->drums, sr);
    mlf_bass_init(&eng->bass, sr);
    mlf_chord_init(&eng->chord, sr);
    mlf_lead_init(&eng->lead, sr);
    mlf_mixer_fx_init(&eng->mixer, sr);
    mlf_seq_init(&eng->seq, sr);
    mlf_seq_sync_tempo(&eng->seq, &eng->project);
}

void mlf_engine_sync_params(mlf_engine_t *eng)
{
    if (!eng) return;
    mlf_seq_sync_tempo(&eng->seq, &eng->project);
}

static void handle_midi_byte(mlf_engine_t *eng, uint8_t b)
{
    eng->midi_rx_msgs++;
    if (b == 0xFAu) {
        mlf_seq_start(&eng->seq, &eng->project);
    } else if (b == 0xFCu) {
        mlf_seq_stop(&eng->seq, &eng->bass, &eng->chord, &eng->lead);
    } else if (b == 0xFBu) {
        eng->seq.playing = true;
    }
}

static void drain_commands(mlf_engine_t *eng)
{
    mlf_msg_t msg;
    while (mlf_spsc_pop(&eng->cmd_q, &msg)) {
        switch (msg.type) {
        case MLF_CMD_PLAY_TOGGLE:
            if (eng->seq.playing) mlf_seq_stop(&eng->seq, &eng->bass, &eng->chord, &eng->lead);
            else mlf_seq_start(&eng->seq, &eng->project);
            break;
        case MLF_CMD_NOTE_ON: {
            uint8_t trk = msg.a % MLF_NUM_TRACKS;
            uint8_t note = msg.b;
            uint8_t vel = msg.c ? msg.c : 100u;
            if (trk == MLF_TRK_DRUMS) {
                uint8_t mask = (uint8_t)(1u << (note % MLF_NUM_DRUM_VOICES));
                mlf_drums_trigger(&eng->drums, mask, vel, 0u, &eng->project.tracks[MLF_TRK_DRUMS]);
            } else if (trk == MLF_TRK_BASS) {
                mlf_bass_note_on(&eng->bass, note, vel, false, &eng->project.tracks[MLF_TRK_BASS]);
            } else if (trk == MLF_TRK_CHORD) {
                mlf_chord_note_on(&eng->chord, note, vel, MLF_VOIC_MAJ9_A, &eng->project.tracks[MLF_TRK_CHORD]);
            } else {
                mlf_lead_note_on(&eng->lead, note, vel, false, &eng->project.tracks[MLF_TRK_LEAD]);
            }
            break;
        }
        case MLF_CMD_NOTE_OFF: {
            uint8_t trk = msg.a % MLF_NUM_TRACKS;
            if (trk == MLF_TRK_BASS) mlf_bass_note_off(&eng->bass);
            else if (trk == MLF_TRK_CHORD) mlf_chord_all_notes_off(&eng->chord);
            else if (trk == MLF_TRK_LEAD) mlf_lead_all_notes_off(&eng->lead);
            break;
        }
        case MLF_CMD_PANIC:
            mlf_bass_note_off(&eng->bass);
            mlf_chord_all_notes_off(&eng->chord);
            mlf_lead_all_notes_off(&eng->lead);
            break;
        case MLF_CMD_MIDI_BYTE:
            handle_midi_byte(eng, msg.a);
            break;
        case MLF_CMD_CHOP_KEYS:
            mlf_chop_set_keys(&eng->mixer.chop, (uint32_t)msg.i32, msg.a, msg.b);
            break;
        default:
            break;
        }
    }
}

void mlf_engine_process(mlf_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;
    drain_commands(eng);

    uint32_t done = 0u;
    while (done < frames) {
        uint32_t chunk = frames - done;
        if (chunk > MLF_MAX_BLOCK_FRAMES) chunk = MLF_MAX_BLOCK_FRAMES;

        uint32_t sub = chunk;
        if (eng->seq.playing) {
            if (eng->seq.sample_in_step == 0u) {
                mlf_seq_tick_sample(&eng->seq, &eng->project, &eng->drums, &eng->bass, &eng->chord, &eng->lead, &eng->rng);
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (sub > rem) sub = rem;
                eng->seq.sample_in_step += (sub - 1u);
                if (eng->seq.sample_in_step >= eng->seq.cur_step_len_samples) {
                    eng->seq.sample_in_step = 0u;
                }
            } else {
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (sub > rem) sub = rem;
                eng->seq.sample_in_step += sub;
                if (eng->seq.sample_in_step >= eng->seq.cur_step_len_samples) {
                    eng->seq.sample_in_step = 0u;
                }
            }
        }

        mlf_drums_process(&eng->drums, &eng->project.tracks[MLF_TRK_DRUMS],
                          eng->buf_l[MLF_TRK_DRUMS], eng->buf_r[MLF_TRK_DRUMS], sub);
        mlf_bass_process(&eng->bass, &eng->project.tracks[MLF_TRK_BASS],
                         eng->buf_l[MLF_TRK_BASS], sub);
        mlf_chord_process(&eng->chord, &eng->project.tracks[MLF_TRK_CHORD],
                          eng->buf_l[MLF_TRK_CHORD], eng->buf_r[MLF_TRK_CHORD], sub);
        mlf_lead_process(&eng->lead, &eng->project.tracks[MLF_TRK_LEAD],
                         eng->buf_l[MLF_TRK_LEAD], eng->buf_r[MLF_TRK_LEAD], sub);

        const float *in_l[MLF_NUM_TRACKS] = {
            eng->buf_l[MLF_TRK_DRUMS], eng->buf_l[MLF_TRK_BASS],
            eng->buf_l[MLF_TRK_CHORD], eng->buf_l[MLF_TRK_LEAD]
        };
        const float *in_r[MLF_NUM_TRACKS] = {
            eng->buf_r[MLF_TRK_DRUMS], eng->buf_l[MLF_TRK_BASS], /* strict mono bass */
            eng->buf_r[MLF_TRK_CHORD], eng->buf_r[MLF_TRK_LEAD]
        };

        mlf_mixer_fx_process(&eng->mixer, &eng->project, in_l, in_r,
                             eng->drums.kick_env_out, &out_lr[done * 2u], sub);
        done += sub;
    }
}

bool mlf_engine_post_play_toggle(mlf_engine_t *eng)
{
    if (!eng) return false;
    mlf_msg_t m = { .type = MLF_CMD_PLAY_TOGGLE };
    return mlf_spsc_push(&eng->cmd_q, &m);
}

bool mlf_engine_post_note(mlf_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on)
{
    if (!eng) return false;
    mlf_msg_t m = { .type = (uint8_t)(on ? MLF_CMD_NOTE_ON : MLF_CMD_NOTE_OFF), .a = track_id, .b = midi_note, .c = vel };
    return mlf_spsc_push(&eng->cmd_q, &m);
}

bool mlf_engine_post_midi_byte(mlf_engine_t *eng, uint8_t byte)
{
    if (!eng) return false;
    mlf_msg_t m = { .type = MLF_CMD_MIDI_BYTE, .a = byte };
    return mlf_spsc_push(&eng->cmd_q, &m);
}

bool mlf_engine_post_panic(mlf_engine_t *eng)
{
    if (!eng) return false;
    mlf_msg_t m = { .type = MLF_CMD_PANIC };
    return mlf_spsc_push(&eng->cmd_q, &m);
}

bool mlf_engine_post_chop_keys(mlf_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    if (!eng) return false;
    mlf_msg_t m = { .type = MLF_CMD_CHOP_KEYS, .a = white_idx, .b = black_idx, .i32 = (int32_t)key_mask };
    return mlf_spsc_push(&eng->cmd_q, &m);
}

size_t mlf_engine_pop_midi_tx(mlf_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && eng->seq.midi_tx_r != eng->seq.midi_tx_w) {
        dst[n++] = eng->seq.midi_tx_buf[eng->seq.midi_tx_r];
        eng->seq.midi_tx_r = (uint8_t)((eng->seq.midi_tx_r + 1u) & 31u);
        eng->midi_tx_bytes++;
    }
    return n;
}
