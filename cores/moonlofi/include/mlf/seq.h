#ifndef MLF_SEQ_H
#define MLF_SEQ_H

#include "mlf/types.h"
#include "mlf/voices.h"
#include "mlf/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MLF_NUM_TRACKS];
    uint8_t  gate_rem[MLF_NUM_TRACKS];
    uint32_t total_steps;

    /* MIDI Clock TX ring */
    uint32_t midi_clk_accum;
    uint8_t  midi_tx_buf[32];
    uint8_t  midi_tx_r, midi_tx_w;

    mlf_automix_t automix;
    float         sr;
} mlf_seq_t;

void mlf_seq_init(mlf_seq_t *seq, float sr);
void mlf_seq_sync_tempo(mlf_seq_t *seq, const mlf_project_t *proj);
void mlf_seq_start(mlf_seq_t *seq, const mlf_project_t *proj);
void mlf_seq_stop(mlf_seq_t *seq, mlf_bass_t *bass, mlf_chord_t *chord, mlf_lead_t *lead);

void mlf_seq_tick_sample(mlf_seq_t *seq,
                         mlf_project_t *proj,
                         mlf_drums_t *drums,
                         mlf_bass_t *bass,
                         mlf_chord_t *chord,
                         mlf_lead_t *lead,
                         uint32_t *rng);

#endif /* MLF_SEQ_H */
