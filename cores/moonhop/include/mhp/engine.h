#ifndef MHP_ENGINE_H
#define MHP_ENGINE_H

#include "mhp/types.h"
#include "mhp/spsc.h"
#include "mhp/voices.h"
#include "mhp/fx.h"
#include "mhp/seq.h"
#include "mhp/gen.h"

#define MHP_MAX_BLOCK_FRAMES 256u

typedef enum {
    MHP_CMD_NONE = 0,
    MHP_CMD_PLAY_TOGGLE,
    MHP_CMD_NOTE_ON,
    MHP_CMD_NOTE_OFF,
    MHP_CMD_PANIC,
    MHP_CMD_MIDI_BYTE,
    MHP_CMD_CHOP_KEYS
} mhp_cmd_type_t;

typedef struct {
    mhp_project_t     project;
    mhp_harmony_ctx_t harmony;
    mhp_drums_t       drums;
    mhp_bass_t        bass;
    mhp_mid_t         mid;
    mhp_hi_t          hi;
    mhp_mixer_fx_t    mixer;
    mhp_seq_t         seq;
    mhp_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MHP_NUM_TRACKS][MHP_MAX_BLOCK_FRAMES];
    float buf_r[MHP_NUM_TRACKS][MHP_MAX_BLOCK_FRAMES];
} mhp_engine_t;

void   mhp_project_init_default(mhp_project_t *proj);
void   mhp_engine_init(mhp_engine_t *eng, uint32_t sample_rate);
void   mhp_engine_sync_params(mhp_engine_t *eng);
void   mhp_engine_process(mhp_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mhp_engine_post_play_toggle(mhp_engine_t *eng);
bool   mhp_engine_post_note(mhp_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mhp_engine_post_midi_byte(mhp_engine_t *eng, uint8_t byte);
bool   mhp_engine_post_panic(mhp_engine_t *eng);
bool   mhp_engine_post_chop_keys(mhp_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mhp_engine_pop_midi_tx(mhp_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MHP_ENGINE_H */
