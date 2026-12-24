/* MOONACID v2.0 — Sample-Accurate 64-Step Polymetric Acid Sequencer + Swing + 24-PPQN MIDI Clock */
#include "mna/seq.h"
#include "mna_dsp_math.h"
#include <string.h>

static void midi_tx_push(mna_seq_t *seq, uint8_t b)
{
    uint8_t next = (uint8_t)((seq->midi_tx_w + 1u) & 63u);
    if (next != seq->midi_tx_r) {
        seq->midi_tx_buf[seq->midi_tx_w] = b;
        seq->midi_tx_w = next;
        seq->midi_tx_bytes++;
    } else {
        seq->midi_tx_drops++;
    }
}

void mna_seq_init(mna_seq_t *seq, float sr)
{
    if (!seq) return;
    memset(seq, 0, sizeof(*seq));
    seq->sr = (sr > 8000.0f) ? sr : 44118.0f;
    mna_automix_init(&seq->automix);
}

void mna_seq_sync_tempo(mna_seq_t *seq, const mna_project_t *proj)
{
    if (!seq || !proj) return;
    float bpm = mna_clampf((float)proj->bpm, 60.0f, 180.0f);
    float pair_samples = (seq->sr * 30.0f) / bpm;
    float sw = mna_clampf((float)proj->swing, 50.0f, 75.0f) * 0.01f;
    uint32_t s_even = (uint32_t)(pair_samples * sw + 0.5f);
    uint32_t s_odd  = (uint32_t)(pair_samples * (1.0f - sw) + 0.5f);
    if (s_even < 64u) s_even = 64u;
    if (s_odd  < 64u) s_odd  = 64u;
    seq->step_samples_even = s_even;
    seq->step_samples_odd  = s_odd;
    if (seq->cur_step_len_samples == 0u) seq->cur_step_len_samples = s_even;

    /* 24 PPQN MIDI clock period = (60 / bpm) / 24 * sr = 2.5 * sr / bpm */
    uint32_t clk_p = (uint32_t)((seq->sr * 2.5f) / bpm + 0.5f);
    if (clk_p < 32u) clk_p = 32u;
    seq->midi_clk_period = clk_p;
}

void mna_seq_start(mna_seq_t *seq, const mna_project_t *proj)
{
    if (!seq || !proj) return;
    mna_seq_sync_tempo(seq, proj);
    seq->playing        = true;
    seq->sample_in_step = 0u;
    seq->total_steps    = 0u;
    seq->midi_clk_phase = 0u;
    seq->last_acid_accent = false;
    seq->last_acid_slide  = false;
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        seq->step_idx[t] = 0u;
        seq->gate_rem[t] = 0u;
    }
    seq->cur_step_len_samples = seq->step_samples_even;
    if (proj->midi_clk_mode == 1u) {
        midi_tx_push(seq, 0xFAu); /* MIDI Start */
    }
}

void mna_seq_stop(mna_seq_t *seq, mna_acid_track_t *acid_a, mna_acid_track_t *acid_b, mna_rave_hi_t *rave_hi)
{
    if (!seq) return;
    bool was_playing = seq->playing;
    seq->playing = false;
    seq->last_acid_accent = false;
    seq->last_acid_slide  = false;
    mna_acid_track_note_off(acid_a);
    mna_acid_track_note_off(acid_b);
    mna_rave_hi_all_notes_off(rave_hi);
    if (was_playing) {
        midi_tx_push(seq, 0xFCu); /* MIDI Stop */
    }
}

static uint8_t sanitize_len(uint8_t l)
{
    if (l < 4u) return 4u;
    if (l > MNA_MAX_STEPS) return MNA_MAX_STEPS;
    return l;
}

static void fire_step(mna_seq_t *seq,
                      mna_project_t *proj,
                      mna_drums_t *drums,
                      mna_acid_track_t *acid_a,
                      mna_acid_track_t *acid_b,
                      mna_rave_hi_t *rave_hi,
                      uint32_t *rng)
{
    const mna_scene_t *sc = &proj->scenes[proj->active_scene % MNA_NUM_SCENES];

    /* Track 1: DRUMS */
    {
        uint8_t len = sanitize_len(proj->tracks[MNA_TRK_DRUMS].length);
        uint8_t s = seq->step_idx[MNA_TRK_DRUMS] % len;
        const mna_drum_step_t *ds = &sc->drums[s];
        if (ds->mask != 0u) {
            mna_drums_trigger(drums, ds->mask, ds->vel, ds->accent_mask, &proj->tracks[MNA_TRK_DRUMS]);
        }
        seq->step_idx[MNA_TRK_DRUMS] = (uint8_t)((s + 1u) % len);
    }

    /* Track 2: ACID A */
    {
        uint8_t len = sanitize_len(proj->tracks[MNA_TRK_ACID_A].length);
        uint8_t s = seq->step_idx[MNA_TRK_ACID_A] % len;
        const mna_mel_step_t *as = &sc->acid_a[s];
        if ((as->flags & MNA_STEP_GATE) && as->note > 0u) {
            bool acc = (as->flags & MNA_STEP_ACCENT) != 0u;
            bool sld = (as->flags & MNA_STEP_SLIDE) != 0u;
            mna_acid_track_note_on(acid_a, as->note, acc, sld, &proj->tracks[MNA_TRK_ACID_A]);
            seq->gate_rem[MNA_TRK_ACID_A] = sld ? 2u : ((as->gate_len > 0u) ? as->gate_len : 1u);
            seq->last_acid_accent = acc;
            seq->last_acid_slide  = sld;
        } else {
            seq->last_acid_accent = false;
            seq->last_acid_slide  = false;
            if (seq->gate_rem[MNA_TRK_ACID_A] > 0u) {
                if (--seq->gate_rem[MNA_TRK_ACID_A] == 0u) {
                    mna_acid_track_note_off(acid_a);
                }
            }
        }
        seq->step_idx[MNA_TRK_ACID_A] = (uint8_t)((s + 1u) % len);
    }

    /* Track 3: ACID B */
    {
        uint8_t len = sanitize_len(proj->tracks[MNA_TRK_ACID_B].length);
        uint8_t s = seq->step_idx[MNA_TRK_ACID_B] % len;
        const mna_mel_step_t *bs = &sc->acid_b[s];
        if ((bs->flags & MNA_STEP_GATE) && bs->note > 0u) {
            bool acc = (bs->flags & MNA_STEP_ACCENT) != 0u;
            bool sld = (bs->flags & MNA_STEP_SLIDE) != 0u;
            mna_acid_track_note_on(acid_b, bs->note, acc, sld, &proj->tracks[MNA_TRK_ACID_B]);
            seq->gate_rem[MNA_TRK_ACID_B] = sld ? 2u : ((bs->gate_len > 0u) ? bs->gate_len : 1u);
        } else if (seq->gate_rem[MNA_TRK_ACID_B] > 0u) {
            if (--seq->gate_rem[MNA_TRK_ACID_B] == 0u) {
                mna_acid_track_note_off(acid_b);
            }
        }
        seq->step_idx[MNA_TRK_ACID_B] = (uint8_t)((s + 1u) % len);
    }

    /* Track 4: RAVE HI */
    {
        uint8_t len = sanitize_len(proj->tracks[MNA_TRK_RAVE_HI].length);
        uint8_t s = seq->step_idx[MNA_TRK_RAVE_HI] % len;
        const mna_mel_step_t *rs = &sc->rave_hi[s];
        if ((rs->flags & MNA_STEP_GATE) && rs->note > 0u) {
            bool sld = (rs->flags & MNA_STEP_SLIDE) != 0u;
            mna_rave_hi_note_on(rave_hi, rs->note, rs->vel, sld, &proj->tracks[MNA_TRK_RAVE_HI]);
            seq->gate_rem[MNA_TRK_RAVE_HI] = (rs->gate_len > 0u) ? rs->gate_len : 3u;
        } else if (seq->gate_rem[MNA_TRK_RAVE_HI] > 0u) {
            if (--seq->gate_rem[MNA_TRK_RAVE_HI] == 0u) {
                mna_rave_hi_all_notes_off(rave_hi);
            }
        }
        seq->step_idx[MNA_TRK_RAVE_HI] = (uint8_t)((s + 1u) % len);
    }

    /* Bar boundary -> Acid DJ Auto-Mix! */
    if (seq->total_steps > 0u && (seq->total_steps & 15u) == 0u && proj->auto_mode) {
        mna_automix_on_bar(&seq->automix, proj, rng);
    }

    seq->total_steps++;
    seq->cur_step_len_samples = (seq->total_steps & 1u) ? seq->step_samples_odd : seq->step_samples_even;
}

void mna_seq_tick_sample(mna_seq_t *seq,
                         mna_project_t *proj,
                         mna_drums_t *drums,
                         mna_acid_track_t *acid_a,
                         mna_acid_track_t *acid_b,
                         mna_rave_hi_t *rave_hi,
                         uint32_t *rng)
{
    if (!seq || !seq->playing) return;

    if (seq->sample_in_step == 0u) {
        fire_step(seq, proj, drums, acid_a, acid_b, rave_hi, rng);
    }

    if (proj->midi_clk_mode == 1u && seq->midi_clk_period > 0u) {
        if (seq->midi_clk_phase == 0u) {
            midi_tx_push(seq, 0xF8u);
        }
        if (++seq->midi_clk_phase >= seq->midi_clk_period) {
            seq->midi_clk_phase = 0u;
        }
    }

    seq->sample_in_step++;
    if (seq->sample_in_step >= seq->cur_step_len_samples) {
        seq->sample_in_step = 0u;
    }
}
