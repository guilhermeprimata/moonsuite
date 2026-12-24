#ifndef MLF_CHOP_H
#define MLF_CHOP_H

#include "mlf/dsp.h"
#include <stdbool.h>
#include <stdint.h>

/* 2:1 decimated stereo ring buffer = 16,384 samples @ 22.059 kHz (~742 ms capture window)
 * Covers full 1/4 beat even at 80 BPM in 64 KiB static SRAM. */
#define MLF_CHOP_BUF_LEN  16384u
#define MLF_CHOP_BUF_MASK (MLF_CHOP_BUF_LEN - 1u)

typedef struct {
    int16_t       buf_l[MLF_CHOP_BUF_LEN];
    int16_t       buf_r[MLF_CHOP_BUF_LEN];
    uint32_t      write_pos;
    uint8_t       decim;

    /* Real-time key state (27 keys: bits 0..26) */
    uint32_t      key_mask;
    uint8_t       active_white; /* 0..15 or 255 if none */
    uint8_t       active_black; /* 0..10 or 255 if none */
    uint8_t       prev_white;
    uint8_t       prev_black;

    /* Time/Loop/Repeat/Reverse/Tape-Stop state */
    float         read_pos;
    float         loop_start;
    float         loop_len;
    float         speed;
    uint32_t      hold_samples;
    uint32_t      gate_phase;
    uint32_t      rng;

    /* Momentary Black-Key DJ FX state */
    mlf_svf_t     dj_l, dj_r;
    float         ring_ph;
    float         crush_l, crush_r;
    uint8_t       crush_cnt;
    float         dub_fb_l, dub_fb_r;
    float         sr;
} mlf_chop_t;

void        mlf_chop_init(mlf_chop_t *c, float sr);
void        mlf_chop_set_keys(mlf_chop_t *c, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
void        mlf_chop_process(mlf_chop_t *c, float *io_l, float *io_r, uint32_t frames, float bpm);
const char *mlf_chop_white_name(uint8_t white_idx);
const char *mlf_chop_black_name(uint8_t black_idx);
int8_t      mlf_key_to_white_idx(uint16_t key_id);
int8_t      mlf_key_to_black_idx(uint16_t key_id);

#endif /* MLF_CHOP_H */
