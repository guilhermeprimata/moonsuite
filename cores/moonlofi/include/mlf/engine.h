#ifndef MLF_ENGINE_H
#define MLF_ENGINE_H

#include "mlf/types.h"
#include "mlf/spsc.h"
#include "mlf/voices.h"
#include "mlf/fx.h"
#include "mlf/seq.h"
#include "mlf/gen.h"

#define MLF_MAX_BLOCK_FRAMES 256u

typedef enum {
    MLF_CMD_NONE = 0,
    MLF_CMD_PLAY_TOGGLE,
    MLF_CMD_NOTE_ON,
    MLF_CMD_NOTE_OFF,
    MLF_CMD_PANIC,
    MLF_CMD_MIDI_BYTE,
    MLF_CMD_CHOP_KEYS
} mlf_cmd_type_t;

typedef struct {
    mlf_project_t     project;
    mlf_harmony_ctx_t harmony;
    mlf_drums_t       drums;
    mlf_bass_t        bass;
    mlf_chord_t       chord;
    mlf_lead_t        lead;
    mlf_mixer_fx_t    mixer;
    mlf_seq_t         seq;
    mlf_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */
    uint32_t          midi_rx_msgs;
    uint32_t          midi_tx_bytes;

    /* Static scratch audio buffers (zero heap allocation) */
    float buf_l[MLF_NUM_TRACKS][MLF_MAX_BLOCK_FRAMES];
    float buf_r[MLF_NUM_TRACKS][MLF_MAX_BLOCK_FRAMES];
} mlf_engine_t;

void   mlf_project_init_default(mlf_project_t *proj);
void   mlf_engine_init(mlf_engine_t *eng, uint32_t sample_rate);
void   mlf_engine_sync_params(mlf_engine_t *eng);
void   mlf_engine_process(mlf_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mlf_engine_post_play_toggle(mlf_engine_t *eng);
bool   mlf_engine_post_note(mlf_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mlf_engine_post_midi_byte(mlf_engine_t *eng, uint8_t byte);
bool   mlf_engine_post_panic(mlf_engine_t *eng);
bool   mlf_engine_post_chop_keys(mlf_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mlf_engine_pop_midi_tx(mlf_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MLF_ENGINE_H */
