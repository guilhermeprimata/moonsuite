#ifndef MHP_SEQ_H
#define MHP_SEQ_H

#include "mhp/types.h"
#include "mhp/voices.h"
#include "mhp/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MHP_NUM_TRACKS];
    uint8_t  gate_rem[MHP_NUM_TRACKS];
    uint32_t total_steps;

    /* MIDI Clock 24 PPQN sync */
    uint32_t midi_clk_accum;
    uint8_t  midi_tx_buf[32];
    uint8_t  midi_tx_r, midi_tx_w;

    mhp_autojam_t autojam;
    float         sr;
} mhp_seq_t;

void mhp_seq_init(mhp_seq_t *seq, float sr);
void mhp_seq_sync_tempo(mhp_seq_t *seq, const mhp_project_t *proj);
void mhp_seq_start(mhp_seq_t *seq, const mhp_project_t *proj);
void mhp_seq_stop(mhp_seq_t *seq, mhp_bass_t *bass, mhp_mid_t *mid, mhp_hi_t *hi);

/* Advance sequencer by 1 sample (returns true if a step fired on any track) */
void mhp_seq_tick_sample(mhp_seq_t *seq,
                         mhp_project_t *proj,
                         mhp_drums_t *drums,
                         mhp_bass_t *bass,
                         mhp_mid_t *mid,
                         mhp_hi_t *hi,
                         uint32_t *rng);

#endif /* MHP_SEQ_H */
