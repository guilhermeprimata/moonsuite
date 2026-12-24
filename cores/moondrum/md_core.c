#include "md/engine.h"
#include <string.h>

static void midi_tx_push(md_engine_t *eng, uint8_t b)
{
    if (!md_spsc_push(&eng->midi_tx_queue, &b)) eng->midi_tx_drops++;
    else eng->midi_tx_bytes++;
}

void md_engine_init(md_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    eng->sample_rate = (sample_rate > 0u) ? sample_rate : MD_DEFAULT_RATE;
    eng->noise_rng = 765421u;
    md_project_init_defaults(&eng->project);
    md_seq_init(&eng->seq);
    md_mixer_init(&eng->mixer, eng->sample_rate);
    md_spsc_init(&eng->cmd_queue, eng->cmd_storage, (uint32_t)sizeof(md_cmd_t), MD_CMD_QUEUE_CAP);
    md_spsc_init(&eng->midi_tx_queue, eng->midi_tx_storage, 1u, MD_MIDI_TX_QUEUE_CAP);
    md_engine_sync_params(eng);
    md_engine_save_recall(eng);
}

void md_engine_sync_params(md_engine_t *eng)
{
    if (!eng) return;
    md_mixer_sync(&eng->mixer, &eng->project, eng->sample_rate);
}

bool md_engine_post_cmd(md_engine_t *eng, const md_cmd_t *cmd)
{
    if (!eng || !cmd) return false;
    if (!md_spsc_push(&eng->cmd_queue, cmd)) {
        eng->cmd_drops++;
        return false;
    }
    return true;
}

bool md_engine_post_chop_keys(md_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    md_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.type  = MD_CMD_CHOP_KEYS;
    cmd.uval  = key_mask & 0x07FFFFFFu;
    cmd.uval2 = ((uint32_t)black_idx << 8) | (uint32_t)white_idx;
    return md_engine_post_cmd(eng, &cmd);
}

bool md_engine_post_midi_byte(md_engine_t *eng, uint8_t byte)
{
    md_cmd_t cmd = { .type = MD_CMD_MIDI_BYTE, .uval = (uint32_t)byte, .fval = 0.0f };
    return md_engine_post_cmd(eng, &cmd);
}

bool md_engine_post_midi_panic(md_engine_t *eng)
{
    md_cmd_t cmd = { .type = MD_CMD_MIDI_PANIC, .uval = 0u, .fval = 0.0f };
    return md_engine_post_cmd(eng, &cmd);
}

size_t md_engine_pop_midi_tx(md_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && md_spsc_pop(&eng->midi_tx_queue, &dst[n])) n++;
    return n;
}

void md_engine_midi_panic(md_engine_t *eng)
{
    if (!eng) return;
    for (uint8_t i = 0u; i < MD_NUM_TRACKS; ++i) {
        eng->voices[i].flam_countdown = 0u;
        if (eng->voices[i].env > 0.0001f) eng->voices[i].tail = 0.985f;
    }
    eng->seq.note_repeat_held = false;
    eng->seq.step_repeat_held = false;
    eng->seq.scatter_held = false;
    md_chop_set_keys(&eng->mixer.chop, 0u, 255u, 255u);
}

void md_engine_hit(md_engine_t *eng, uint8_t trk, uint8_t vel, uint8_t flags)
{
    md_voice_trigger(eng, trk, vel, flags);
}

void md_engine_save_recall(md_engine_t *eng)
{
    if (!eng) return;
    eng->recall_snapshot = eng->project.patterns[eng->project.active_pattern % MD_MAX_PATTERNS];
    eng->has_recall = true;
}

bool md_engine_apply_recall(md_engine_t *eng)
{
    if (!eng || !eng->has_recall) return false;
    eng->project.patterns[eng->project.active_pattern % MD_MAX_PATTERNS] = eng->recall_snapshot;
    return true;
}

void md_engine_save_undo(md_engine_t *eng, uint8_t edit_part)
{
    if (!eng) return;
    eng->undo_part = eng->project.patterns[eng->project.active_pattern % MD_MAX_PATTERNS].parts[edit_part & 1u];
    eng->has_undo = true;
}

bool md_engine_apply_undo(md_engine_t *eng, uint8_t edit_part)
{
    if (!eng || !eng->has_undo) return false;
    eng->project.patterns[eng->project.active_pattern % MD_MAX_PATTERNS].parts[edit_part & 1u] = eng->undo_part;
    return true;
}

/* GM Drum Note Map (TR-8 / RD-8 standard MIDI note assignments) */
static int gm_note_to_track(uint8_t note)
{
    switch (note) {
    case 35: case 36: return MD_TRK_BD;
    case 38: case 40: return MD_TRK_SD;
    case 41: case 43: return MD_TRK_LT;
    case 45: case 47: return MD_TRK_MT;
    case 48: case 50: return MD_TRK_HT;
    case 37: case 75: return MD_TRK_RS;
    case 39: case 70: return MD_TRK_CP;
    case 42: case 44: return MD_TRK_CH;
    case 46:          return MD_TRK_OH;
    case 49: case 51: case 52: case 55: case 57: return MD_TRK_CY;
    case 56:          return MD_TRK_CB;
    default:          return -1;
    }
}

static void handle_midi_channel(md_engine_t *eng, uint8_t status, uint8_t d0, uint8_t d1)
{
    uint8_t type = (uint8_t)(status & 0xF0u);
    uint8_t ch   = (uint8_t)(status & 0x0Fu);
    eng->midi_rx.rx_msgs++;

    if (type == 0x90u && d1 == 0u) type = 0x80u; /* vel=0 NoteOn == NoteOff */

    if (type == 0x90u) {
        if (ch == (eng->project.midi_channel & 0x0Fu) || ch == 9u) {
            int trk = gm_note_to_track(d0);
            if (trk >= 0) {
                uint8_t fl = (d1 >= 110u) ? MD_STEP_ACCENT : 0u;
                md_voice_trigger(eng, (uint8_t)trk, d1, fl);
            }
        }
    } else if (type == 0xB0u) {
        if (d0 == 120u || d0 == 123u) {
            md_engine_midi_panic(eng);
        } else if (d0 == 74u) {
            eng->project.fx.filter_cutoff = (uint8_t)((d1 * 100u) / 127u);
        } else if (d0 == 71u) {
            eng->project.fx.filter_reso = (uint8_t)((d1 * 85u) / 127u);
        }
    }
}

void md_engine_handle_midi_byte(md_engine_t *eng, uint8_t byte)
{
    if (!eng) return;
    md_midi_rx_t *rx = &eng->midi_rx;
    rx->rx_bytes++;

    if (byte >= 0xF8u) {
        if (byte == 0xFAu) {
            md_seq_start(eng);
            rx->ext_tick_counter = 0u;
            eng->midi_clk_phase = 0u;
            rx->rx_msgs++;
        } else if (byte == 0xFBu) {
            eng->seq.running = true;
            rx->rx_msgs++;
        } else if (byte == 0xFCu) {
            md_seq_stop(eng);
            md_engine_midi_panic(eng);
            rx->rx_msgs++;
        } else if (byte == 0xF8u) {
            rx->ext_tick_counter++;
            rx->rx_msgs++;
            if (eng->project.midi_clock_mode >= 2u && eng->seq.running) {
                /* 24 PPQN: 6 ticks per 16th note */
                if ((rx->ext_tick_counter % 6u) == 1u) {
                    eng->seq.sub = 0u;
                    eng->seq.next_pulse = 1u;
                    md_seq_tick_sample(eng);
                    eng->seq.step = (uint8_t)((eng->seq.step + 1u) % 16u);
                }
            }
        }
        return;
    }

    if (byte == 0xF0u) {
        if (rx->in_sysex) rx->sysex_aborts++;
        rx->in_sysex = true;
        rx->running_status = 0u;
        rx->data_len = 0u;
        rx->expected_len = 0u;
        return;
    }
    if (byte == 0xF7u) {
        rx->in_sysex = false;
        rx->data_len = 0u;
        return;
    }
    if (byte & 0x80u) {
        if (rx->in_sysex) { rx->in_sysex = false; rx->sysex_aborts++; }
        if (byte < 0xF0u) {
            rx->running_status = byte;
            uint8_t hi = (uint8_t)(byte & 0xF0u);
            rx->expected_len = (hi == 0xC0u || hi == 0xD0u) ? 1u : 2u;
            rx->data_len = 0u;
        } else {
            rx->running_status = 0u;
            rx->expected_len = (byte == 0xF2u) ? 2u : ((byte == 0xF1u || byte == 0xF3u) ? 1u : 0u);
            rx->data_len = 0u;
        }
        return;
    }

    if (rx->in_sysex || rx->running_status == 0u || rx->expected_len == 0u) return;
    rx->data[rx->data_len++] = byte;
    if (rx->data_len >= rx->expected_len) {
        uint8_t d0 = rx->data[0];
        uint8_t d1 = (rx->expected_len >= 2u) ? rx->data[1] : 0u;
        rx->data_len = 0u;
        handle_midi_channel(eng, rx->running_status, d0, d1);
    }
}

static void drain_cmds(md_engine_t *eng)
{
    md_cmd_t cmd;
    while (md_spsc_pop(&eng->cmd_queue, &cmd)) {
        switch (cmd.type) {
        case MD_CMD_PLAY:
            md_seq_start(eng);
            eng->midi_clk_phase = 0u;
            if (eng->project.midi_clock_mode == 1u) {
                midi_tx_push(eng, 0xFAu);
                midi_tx_push(eng, 0xF8u);
                eng->midi_ticks_sent = 1u;
            }
            break;
        case MD_CMD_STOP:
            md_seq_stop(eng);
            if (eng->project.midi_clock_mode == 1u) midi_tx_push(eng, 0xFCu);
            break;
        case MD_CMD_QUANTIZED_RESUME:
            eng->seq.quantized_resume_armed = true;
            break;
        case MD_CMD_HIT: {
            uint8_t trk = (uint8_t)((cmd.uval >> 16) & 0xFFu);
            uint8_t vel = (uint8_t)((cmd.uval >> 8) & 0xFFu);
            uint8_t fl  = (uint8_t)(cmd.uval & 0xFFu);
            md_voice_trigger(eng, trk, vel, fl);
            break;
        }
        case MD_CMD_FILL_SET:
            eng->seq.fill_held = (cmd.uval != 0u);
            break;
        case MD_CMD_SCATTER_SET:
            eng->seq.scatter_held = (cmd.uval != 0u);
            break;
        case MD_CMD_NOTE_REPEAT_SET:
            eng->seq.note_repeat_held = (((cmd.uval >> 16) & 1u) != 0u);
            eng->seq.note_repeat_div = (uint8_t)((cmd.uval >> 8) & 0xFFu);
            eng->seq.note_repeat_track = (uint8_t)(cmd.uval & 0xFFu) % MD_NUM_TRACKS;
            break;
        case MD_CMD_STEP_REPEAT_SET:
            if (((cmd.uval >> 8) & 1u) != 0u) {
                if (!eng->seq.step_repeat_held) {
                    eng->seq.step_repeat_anchor = (uint8_t)(eng->seq.count > 0u ? (eng->seq.count - 1u) : 0u);
                }
                eng->seq.step_repeat_held = true;
                eng->seq.step_repeat_len = (uint8_t)(cmd.uval & 0xFFu);
                if (eng->seq.step_repeat_len == 0u) eng->seq.step_repeat_len = 2u;
            } else {
                eng->seq.step_repeat_held = false;
            }
            break;
        case MD_CMD_CHOP_KEYS:
            md_chop_set_keys(&eng->mixer.chop, cmd.uval,
                             (uint8_t)(cmd.uval2 & 0xFFu),
                             (uint8_t)((cmd.uval2 >> 8) & 0xFFu));
            break;
        case MD_CMD_MIDI_BYTE:
            md_engine_handle_midi_byte(eng, (uint8_t)(cmd.uval & 0xFFu));
            break;
        case MD_CMD_MIDI_PANIC:
            md_engine_midi_panic(eng);
            break;
        case MD_CMD_SYNC_PROJECT:
            md_engine_sync_params(eng);
            break;
        default:
            break;
        }
    }
}

void md_engine_process(md_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;
    drain_cmds(eng);
    md_mixer_process_block(eng, out_lr, frames);
}
