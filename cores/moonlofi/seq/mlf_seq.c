/* MOONLOFI Sample-Accurate 64-Step Sequencer with Laid-Back Dilla Swing & MIDI Clock */
#include "mlf/seq.h"
#include <string.h>

static void midi_tx_push(mlf_seq_t *seq, uint8_t b)
{
    uint8_t next = (uint8_t)((seq->midi_tx_w + 1u) & 31u);
    if (next != seq->midi_tx_r) {
        seq->midi_tx_buf[seq->midi_tx_w] = b;
        seq->midi_tx_w = next;
    }
}

void mlf_seq_init(mlf_seq_t *seq, float sr)
{
    if (!seq) return;
    memset(seq, 0, sizeof(*seq));
    seq->sr = (sr > 8000.0f) ? sr : 44118.0f;
    mlf_automix_init(&seq->automix);
}

void mlf_seq_sync_tempo(mlf_seq_t *seq, const mlf_project_t *proj)
{
    if (!seq || !proj) return;
    float bpm = mlf_clampf((float)proj->bpm, 60.0f, 150.0f);
    float pair_samples = (seq->sr * 30.0f) / bpm;
    float sw = mlf_clampf((float)proj->swing, 50.0f, 75.0f) * 0.01f;
    uint32_t s_even = (uint32_t)(pair_samples * sw + 0.5f);
    uint32_t s_odd  = (uint32_t)(pair_samples * (1.0f - sw) + 0.5f);
    if (s_even < 64u) s_even = 64u;
    if (s_odd  < 64u) s_odd  = 64u;
    seq->step_samples_even = s_even;
    seq->step_samples_odd  = s_odd;
    if (seq->cur_step_len_samples == 0u) seq->cur_step_len_samples = s_even;
}

void mlf_seq_start(mlf_seq_t *seq, const mlf_project_t *proj)
{
    if (!seq || !proj) return;
    mlf_seq_sync_tempo(seq, proj);
    seq->playing = true;
    seq->sample_in_step = 0u;
    seq->total_steps = 0u;
    seq->midi_clk_accum = 0u;
    for (uint8_t t = 0u; t < MLF_NUM_TRACKS; ++t) {
        seq->step_idx[t] = 0u;
        seq->gate_rem[t] = 0u;
    }
    seq->cur_step_len_samples = seq->step_samples_even;
    midi_tx_push(seq, 0xFAu);
}

void mlf_seq_stop(mlf_seq_t *seq, mlf_bass_t *bass, mlf_chord_t *chord, mlf_lead_t *lead)
{
    if (!seq) return;
    seq->playing = false;
    mlf_bass_note_off(bass);
    mlf_chord_all_notes_off(chord);
    mlf_lead_all_notes_off(lead);
    midi_tx_push(seq, 0xFCu);
}

static uint8_t sanitize_len(uint8_t l)
{
    if (l < 4u) return 4u;
    if (l > MLF_MAX_STEPS) return MLF_MAX_STEPS;
    return l;
}

static void fire_step(mlf_seq_t *seq,
                      mlf_project_t *proj,
                      mlf_drums_t *drums,
                      mlf_bass_t *bass,
                      mlf_chord_t *chord,
                      mlf_lead_t *lead,
                      uint32_t *rng)
{
    const mlf_scene_t *sc = &proj->scenes[proj->active_scene % MLF_NUM_SCENES];

    /* Track 1: Drums */
    {
        uint8_t len = sanitize_len(proj->tracks[MLF_TRK_DRUMS].length);
        uint8_t s = seq->step_idx[MLF_TRK_DRUMS] % len;
        const mlf_drum_step_t *ds = &sc->drums[s];
        if (ds->mask != 0u) {
            mlf_drums_trigger(drums, ds->mask, ds->vel, ds->accent_mask, &proj->tracks[MLF_TRK_DRUMS]);
        }
        seq->step_idx[MLF_TRK_DRUMS] = (uint8_t)((s + 1u) % len);
    }

    /* Track 2: Bass */
    {
        uint8_t len = sanitize_len(proj->tracks[MLF_TRK_BASS].length);
        uint8_t s = seq->step_idx[MLF_TRK_BASS] % len;
        const mlf_mel_step_t *bs = &sc->bass[s];
        if ((bs->flags & 1u) && bs->note > 0u) {
            bool slide = (bs->flags & 2u) != 0u;
            mlf_bass_note_on(bass, bs->note, bs->vel, slide, &proj->tracks[MLF_TRK_BASS]);
            seq->gate_rem[MLF_TRK_BASS] = (bs->gate_len > 0u) ? bs->gate_len : 2u;
        } else if (seq->gate_rem[MLF_TRK_BASS] > 0u) {
            if (--seq->gate_rem[MLF_TRK_BASS] == 0u) {
                mlf_bass_note_off(bass);
            }
        }
        seq->step_idx[MLF_TRK_BASS] = (uint8_t)((s + 1u) % len);
    }

    /* Track 3: Chords / Keys */
    {
        uint8_t len = sanitize_len(proj->tracks[MLF_TRK_CHORD].length);
        uint8_t s = seq->step_idx[MLF_TRK_CHORD] % len;
        const mlf_mel_step_t *cs = &sc->chord[s];
        if ((cs->flags & 1u) && cs->note > 0u) {
            mlf_chord_voicing_t v = (mlf_chord_voicing_t)((cs->flags >> 4) & 0x0Fu);
            mlf_chord_note_on(chord, cs->note, cs->vel, v, &proj->tracks[MLF_TRK_CHORD]);
            seq->gate_rem[MLF_TRK_CHORD] = (cs->gate_len > 0u) ? cs->gate_len : 6u;
        } else if (seq->gate_rem[MLF_TRK_CHORD] > 0u) {
            if (--seq->gate_rem[MLF_TRK_CHORD] == 0u) {
                mlf_chord_all_notes_off(chord);
            }
        }
        seq->step_idx[MLF_TRK_CHORD] = (uint8_t)((s + 1u) % len);
    }

    /* Track 4: Lead / Texture */
    {
        uint8_t len = sanitize_len(proj->tracks[MLF_TRK_LEAD].length);
        uint8_t s = seq->step_idx[MLF_TRK_LEAD] % len;
        const mlf_mel_step_t *ls = &sc->lead[s];
        if ((ls->flags & 1u) && ls->note > 0u) {
            bool slide = (ls->flags & 2u) != 0u;
            mlf_lead_note_on(lead, ls->note, ls->vel, slide, &proj->tracks[MLF_TRK_LEAD]);
            seq->gate_rem[MLF_TRK_LEAD] = (ls->gate_len > 0u) ? ls->gate_len : 4u;
        } else if (seq->gate_rem[MLF_TRK_LEAD] > 0u) {
            if (--seq->gate_rem[MLF_TRK_LEAD] == 0u) {
                mlf_lead_all_notes_off(lead);
            }
        }
        seq->step_idx[MLF_TRK_LEAD] = (uint8_t)((s + 1u) % len);
    }

    /* Bar boundary -> Cozy Tape Auto-Mix! */
    if (seq->total_steps > 0u && (seq->total_steps & 15u) == 0u && proj->auto_mode) {
        mlf_automix_on_bar(&seq->automix, proj, rng);
    }

    seq->total_steps++;
    seq->cur_step_len_samples = (seq->total_steps & 1u) ? seq->step_samples_odd : seq->step_samples_even;
}

void mlf_seq_tick_sample(mlf_seq_t *seq,
                         mlf_project_t *proj,
                         mlf_drums_t *drums,
                         mlf_bass_t *bass,
                         mlf_chord_t *chord,
                         mlf_lead_t *lead,
                         uint32_t *rng)
{
    if (!seq || !seq->playing) return;

    if (seq->sample_in_step == 0u) {
        fire_step(seq, proj, drums, bass, chord, lead, rng);
        midi_tx_push(seq, 0xF8u);
    }

    seq->sample_in_step++;
    if (seq->sample_in_step >= seq->cur_step_len_samples) {
        seq->sample_in_step = 0u;
    }
}
