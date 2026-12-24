#ifndef MD_ENGINE_H
#define MD_ENGINE_H

#include "md/types.h"
#include "md/spsc.h"
#include "md/model.h"
#include "md/chop.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float    phase;
    float    phase2;
    float    phase3;
    float    env;
    float    tail;
    float    bend;
    float    prev;
    float    tone;
    float    tone2;
    float    strength;
    float    last_out;
    float    declick_src;
    uint32_t age;
    uint8_t  declick_cnt;
    uint8_t  accented;
    uint8_t  step_dly;
    uint8_t  step_rev;
    /* Flam grace hit scheduler */
    uint16_t flam_countdown;
    uint8_t  flam_vel;
    uint8_t  flam_flags;
} md_voice_state_t;

/* Compact stereo Tempo-Synced Delay (4096 * 2 * int16 = 16 KiB SRAM) */
#define MD_DELAY_LEN 4096u
typedef struct {
    int16_t  buf_l[MD_DELAY_LEN];
    int16_t  buf_r[MD_DELAY_LEN];
    uint32_t wr;
    uint32_t delay_frames;
    uint32_t active_frames;
    uint8_t  decim;
    float    prev_l, prev_r;
    float    lp_l, lp_r;
    float    out_l, out_r;
} md_delay_t;

/* Compact 4x4 Householder FDN Reverb (~9.2 KiB SRAM, 2:1 decimated for low CPU & lush tail) */
#define MD_REV_L0 797u
#define MD_REV_L1 1031u
#define MD_REV_L2 1277u
#define MD_REV_L3 1511u
typedef struct {
    int16_t  d0[MD_REV_L0];
    int16_t  d1[MD_REV_L1];
    int16_t  d2[MD_REV_L2];
    int16_t  d3[MD_REV_L3];
    uint32_t idx[4];
    uint32_t active_frames;
    uint8_t  decim;
    float    prev_in;
    float    out_l, out_r;
    float    lp[4];
} md_reverb_t;

/* Selectable-group Wave Designer + Dual-Mode LP/HP SVF Filter */
typedef struct {
    float env_fast;
    float env_slow;
    float svf_ic1_l, svf_ic2_l;
    float svf_ic1_r, svf_ic2_r;
} md_wave_bus_t;

#define MD_MIXER_CHUNK_MAX 256u

typedef struct {
    float         gain[MD_NUM_TRACKS];
    float         live_lpf[MD_NUM_TRACKS];
    float         live_sat[MD_NUM_TRACKS];
    float         live_lp_state[MD_NUM_TRACKS];
    uint16_t      live_mute_mask;
    uint16_t      live_solo_mask;
    md_wave_bus_t wave;
    md_delay_t    delay;
    md_reverb_t   reverb;
    md_chop_t     chop;
    float         chop_blk_l[MD_MIXER_CHUNK_MAX];
    float         chop_blk_r[MD_MIXER_CHUNK_MAX];
    float         dry_blk_l[MD_MIXER_CHUNK_MAX];
    float         dry_blk_r[MD_MIXER_CHUNK_MAX];
    float         dly_in_l[MD_MIXER_CHUNK_MAX];
    float         dly_in_r[MD_MIXER_CHUNK_MAX];
    float         rev_in_m[MD_MIXER_CHUNK_MAX];
    float         lim_env;
    float         master_gain;
    float         peak[MD_NUM_TRACKS];
} md_mixer_state_t;

typedef enum {
    MD_AMIX_GROOVE = 0, /* Bars 0..3: original pattern + bar 4 snare/clap roll fill */
    MD_AMIX_LIFT   = 1, /* Bars 4..7: ride/OH lift + bar 8 snare/clap build roll */
    MD_AMIX_BREAK  = 2, /* Bars 8..9: kick-out breakdown + DJ HPF tension sweep on bar 10 */
    MD_AMIX_HOOK   = 3, /* Bars 10..13: kick slam drop + full kit lift + CAOS morphs */
    MD_AMIX_FILL   = 4  /* Bars 14..15: high-energy turnaround + bar 16 fill */
} md_automix_phase_t;

typedef struct {
    bool               active;
    uint8_t            bar;            /* 0..15 */
    uint8_t            step_in_bar;    /* 0..15 */
    md_automix_phase_t phase;
    bool               roll_fill_active;
    uint8_t            saved_pat_idx;

    /* Snapshot restored cleanly when Auto-Mix turns OFF */
    bool               has_snapshot;
    uint16_t           orig_mute_mask;
    uint8_t            orig_filter_mode;
    uint8_t            orig_filter_cutoff;
    uint8_t            orig_filter_reso;
    uint8_t            orig_filter_mix;
    uint8_t            orig_master_drive;
    uint8_t            orig_sat_mix;
    int8_t             orig_wave_attack;
    uint8_t            orig_warm[MD_NUM_TRACKS];
    int8_t             orig_tune[MD_NUM_TRACKS];
    uint8_t            orig_level[MD_NUM_TRACKS];
    uint8_t            target_level[MD_NUM_TRACKS];
    md_part_t          orig_part_a;
} md_automix_t;

typedef struct {
    bool     running;
    bool     fill_held;
    bool     scatter_held;
    bool     note_repeat_held;
    uint8_t  note_repeat_track;
    uint8_t  note_repeat_div;   /* 1, 2, 4, 8 */
    bool     step_repeat_held;
    uint8_t  step_repeat_len;   /* 1, 2, 4, 8 steps */
    uint8_t  step_repeat_anchor;
    bool     quantized_resume_armed;

    uint32_t phase;             /* exact 24 MHz reference phase scaled by BPM */
    uint32_t period;
    uint32_t sub_thresh;        /* cached (period >> 3) * (sub + 1) */
    uint32_t count;             /* continuous master 16th counter (NEVER drifts!) */
    uint32_t loop_count;
    uint8_t  part;              /* playing part 0=A, 1=B */
    uint8_t  step;              /* 0..63 */
    uint8_t  sub;               /* 0..7 micro-subdivisions per step */
    uint8_t  parity;
    uint8_t  next_pulse;

    /* Song mode playback */
    uint8_t  song_pos;
    uint8_t  song_rep_left;
    /* Scatter audio gate envelope (smooth, zero-click) */
    float        scatter_env;
    uint32_t     rng;
    md_automix_t automix;
} md_seq_state_t;

typedef enum {
    MD_CMD_NONE = 0,
    MD_CMD_PLAY,
    MD_CMD_STOP,
    MD_CMD_QUANTIZED_RESUME,
    MD_CMD_HIT,             /* uval: (trk << 16) | (vel << 8) | flags */
    MD_CMD_FILL_SET,        /* uval: 0/1 */
    MD_CMD_SCATTER_SET,     /* uval: 0/1 */
    MD_CMD_NOTE_REPEAT_SET, /* uval: (held << 16) | (div << 8) | trk */
    MD_CMD_STEP_REPEAT_SET, /* uval: (held << 8) | len */
    MD_CMD_CHOP_KEYS,       /* uval: key_mask (27b), uval2: (black << 8) | white */
    MD_CMD_MIDI_BYTE,
    MD_CMD_MIDI_PANIC,
    MD_CMD_SYNC_PROJECT
} md_cmd_type_t;

typedef struct {
    md_cmd_type_t type;
    uint32_t      uval;
    uint32_t      uval2;
    float         fval;
} md_cmd_t;

typedef struct {
    uint8_t  running_status;
    uint8_t  data[2];
    uint8_t  data_len;
    uint8_t  expected_len;
    bool     in_sysex;
    uint32_t rx_bytes;
    uint32_t rx_msgs;
    uint32_t sysex_aborts;
    uint32_t ext_tick_counter;
} md_midi_rx_t;

#define MD_CMD_QUEUE_CAP     128u
#define MD_MIDI_TX_QUEUE_CAP 128u
#define MD_SCOPE_LEN         128u

typedef struct {
    uint32_t         sample_rate;
    md_project_t     project;
    md_pattern_t     recall_snapshot; /* Recall non-destructive performance restore */
    bool             has_recall;
    md_part_t        undo_part;       /* 1-level undo for pattern clear/edit */
    bool             has_undo;

    md_seq_state_t   seq;
    md_voice_state_t voices[MD_NUM_TRACKS];
    uint16_t         active_voice_mask;
    md_mixer_state_t mixer;
    uint32_t         noise_rng;

    float            scope_buf[MD_SCOPE_LEN];
    uint32_t         scope_pos;

    md_spsc_t        cmd_queue;
    md_cmd_t         cmd_storage[MD_CMD_QUEUE_CAP];
    uint32_t         cmd_drops;

    md_spsc_t        midi_tx_queue;
    uint8_t          midi_tx_storage[MD_MIDI_TX_QUEUE_CAP];
    uint32_t         midi_tx_drops;
    uint32_t         midi_tx_bytes;
    uint32_t         midi_clk_phase;
    uint32_t         midi_ticks_sent;
    md_midi_rx_t     midi_rx;
} md_engine_t;

void   md_engine_init(md_engine_t *eng, uint32_t sample_rate);
void   md_engine_sync_params(md_engine_t *eng);
bool   md_engine_post_cmd(md_engine_t *eng, const md_cmd_t *cmd);
bool   md_engine_post_chop_keys(md_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
bool   md_engine_post_midi_byte(md_engine_t *eng, uint8_t byte);
bool   md_engine_post_midi_panic(md_engine_t *eng);
void   md_engine_handle_midi_byte(md_engine_t *eng, uint8_t byte);
void   md_engine_midi_panic(md_engine_t *eng);
size_t md_engine_pop_midi_tx(md_engine_t *eng, uint8_t *dst, size_t max_len);
void   md_engine_hit(md_engine_t *eng, uint8_t trk, uint8_t vel, uint8_t flags);
void   md_engine_save_recall(md_engine_t *eng);
bool   md_engine_apply_recall(md_engine_t *eng);
void   md_engine_save_undo(md_engine_t *eng, uint8_t edit_part);
bool   md_engine_apply_undo(md_engine_t *eng, uint8_t edit_part);
void   md_engine_process(md_engine_t *eng, float *out_lr, uint32_t frames);

/* Internal voice/mixer/seq hooks */
void  md_voice_trigger(md_engine_t *eng, uint8_t trk, uint8_t vel, uint8_t flags);
float md_voice_tick(md_engine_t *eng, uint8_t trk);
void  md_mixer_init(md_mixer_state_t *mx, uint32_t sr);
void  md_mixer_sync(md_mixer_state_t *mx, const md_project_t *proj, uint32_t sr);
void  md_mixer_process_frame(md_engine_t *eng, const float v_out[MD_NUM_TRACKS], float *out_l, float *out_r);
void  md_mixer_process_block(md_engine_t *eng, float *out_lr, uint32_t frames);
void  md_seq_init(md_seq_state_t *s);
void  md_seq_start(md_engine_t *eng);
void  md_seq_stop(md_engine_t *eng);
void  md_seq_tick_sample(md_engine_t *eng);

/* 16-bar Club Drum Machine Auto-Mix Arranger */
void        md_automix_init(md_automix_t *am);
void        md_automix_set_active(md_engine_t *eng, bool on);
void        md_automix_on_bar(md_engine_t *eng);
void        md_automix_on_step(md_engine_t *eng, uint8_t step_in_bar);
const char *md_automix_phase_short(md_automix_phase_t phase);

#ifdef __cplusplus
}
#endif

#endif /* MD_ENGINE_H */
