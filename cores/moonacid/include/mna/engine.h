#ifndef MNA_ENGINE_H
#define MNA_ENGINE_H

#include "mna/types.h"
#include "mna/spsc.h"
#include "mna/voices.h"
#include "mna/fx.h"
#include "mna/gen.h"
#include "mna/seq.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_MAX_BLOCK_FRAMES 256u
#define MNA_CMD_QUEUE_CAP    64u

typedef enum {
    MNA_CMD_NONE = 0,
    MNA_CMD_PLAY_TOGGLE,
    MNA_CMD_SEQ_START,
    MNA_CMD_SEQ_STOP,
    MNA_CMD_SYNC_PROJECT,
    MNA_CMD_NOTE_ON,
    MNA_CMD_NOTE_OFF,
    MNA_CMD_PANIC,
    MNA_CMD_MIDI_BYTE,
    MNA_CMD_CHOP_KEYS
} mna_cmd_type_t;

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
} mna_cmd_t;

/* Lightweight MIDI RX state (handles NoteOn/Off, vel=0 NoteOff, CC74/71/123, SysEx abort) */
typedef struct {
    uint8_t  status;
    uint8_t  d0;
    uint8_t  d_idx;
    bool     in_sysex;
    uint8_t  active_note[2]; /* 0xFF if idle */
    uint32_t rx_msgs;
    uint32_t sysex_aborts;
} mna_midi_rx_t;

typedef struct {
    uint32_t          sr;
    uint32_t          rng;
    uint32_t          dirty_gen; /* incremented when user mutates project */

    mna_project_t     project;
    mna_harmony_ctx_t harmony;

    mna_drums_t       drums;
    mna_acid_track_t  acid_a;
    mna_acid_track_t  acid_b;
    mna_rave_hi_t     rave_hi;
    mna_mixer_fx_t    mixer;
    mna_seq_t         seq;
    mna_midi_rx_t     midi_rx;

    /* Lock-free UI -> Audio SPSC command queue */
    mna_spsc_t        cmd_q;
    mna_cmd_t         cmd_storage[MNA_CMD_QUEUE_CAP];

    /* Static per-track stereo scratch buffers (zero heap) */
    float             buf_l[MNA_NUM_TRACKS][MNA_MAX_BLOCK_FRAMES];
    float             buf_r[MNA_NUM_TRACKS][MNA_MAX_BLOCK_FRAMES];
} mna_engine_t;

void   mna_project_init_default(mna_project_t *proj);
void   mna_engine_init(mna_engine_t *eng, uint32_t sample_rate);
void   mna_engine_sync_params(mna_engine_t *eng);
void   mna_engine_process(mna_engine_t *eng, float *out_lr, uint32_t frames);

/* UI -> Audio lock-free command helpers */
bool   mna_engine_post_cmd(mna_engine_t *eng, const mna_cmd_t *cmd);
bool   mna_engine_post_play_toggle(mna_engine_t *eng);
bool   mna_engine_post_note(mna_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mna_engine_post_midi_byte(mna_engine_t *eng, uint8_t byte);
bool   mna_engine_post_midi_panic(mna_engine_t *eng);
bool   mna_engine_post_chop_keys(mna_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
void   mna_engine_handle_midi_byte(mna_engine_t *eng, uint8_t byte);
void   mna_engine_midi_panic(mna_engine_t *eng);
size_t mna_engine_pop_midi_tx(mna_engine_t *eng, uint8_t *dst, size_t max_len);

#ifdef __cplusplus
}
#endif

#endif /* MNA_ENGINE_H */
