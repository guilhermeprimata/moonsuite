#ifndef MNA_SEQ_H
#define MNA_SEQ_H

#include "mna/types.h"
#include "mna/voices.h"
#include "mna/gen.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float         sr;
    bool          playing;
    uint32_t      sample_in_step;
    uint32_t      step_samples_even;
    uint32_t      step_samples_odd;
    uint32_t      cur_step_len_samples;
    uint8_t       step_idx[MNA_NUM_TRACKS];
    uint8_t       gate_rem[MNA_NUM_TRACKS];
    uint32_t      total_steps;

    /* Live Acid status indicators for Acid Blob mascot reactivity */
    bool          last_acid_accent;
    bool          last_acid_slide;

    /* Acid DJ Auto-Mix arranger */
    mna_automix_t automix;

    /* MIDI Clock TX ring (0xFA Start, 0xF8 Clock, 0xFC Stop) */
    uint8_t       midi_tx_buf[64];
    uint8_t       midi_tx_r;
    uint8_t       midi_tx_w;
    uint32_t      midi_clk_phase;
    uint32_t      midi_clk_period;
    uint32_t      midi_tx_bytes;
    uint32_t      midi_tx_drops;
} mna_seq_t;

void mna_seq_init(mna_seq_t *seq, float sr);
void mna_seq_sync_tempo(mna_seq_t *seq, const mna_project_t *proj);
void mna_seq_start(mna_seq_t *seq, const mna_project_t *proj);
void mna_seq_stop(mna_seq_t *seq, mna_acid_track_t *acid_a, mna_acid_track_t *acid_b, mna_rave_hi_t *rave_hi);
void mna_seq_tick_sample(mna_seq_t *seq,
                         mna_project_t *proj,
                         mna_drums_t *drums,
                         mna_acid_track_t *acid_a,
                         mna_acid_track_t *acid_b,
                         mna_rave_hi_t *rave_hi,
                         uint32_t *rng);

#ifdef __cplusplus
}
#endif

#endif /* MNA_SEQ_H */
