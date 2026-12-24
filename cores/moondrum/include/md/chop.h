#ifndef MD_CHOP_H
#define MD_CHOP_H

#include "md/types.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 2:1 decimated stereo ring buffer = 16,384 samples @ 22.059 kHz (~742 ms capture window)
 * Covers full 1/4 beat even at 80 BPM in just 64 KiB static SRAM! */
#define MD_CHOP_BUF_LEN   16384u
#define MD_CHOP_BUF_MASK  (MD_CHOP_BUF_LEN - 1u)

#define MD_CHOP_GROUP_KICK  0u /* BD */
#define MD_CHOP_GROUP_SDCP  1u /* SD + CP */
#define MD_CHOP_GROUP_HATS  2u /* CH + OH */
#define MD_CHOP_GROUP_PERC  3u /* CY + CB + RS + LT + MT + HT */
#define MD_CHOP_NUM_GROUPS  4u

typedef struct {
    float ic1eq;
    float ic2eq;
    float a1;
    float a2;
    float a3;
    float k;
    float g;
} md_chop_svf_t;

typedef struct {
    int16_t       buf_l[MD_CHOP_BUF_LEN];
    int16_t       buf_r[MD_CHOP_BUF_LEN];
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
    md_chop_svf_t dj_l;
    md_chop_svf_t dj_r;
    float         ring_ph;
    float         crush_l;
    float         crush_r;
    uint8_t       crush_cnt;
    float         dub_fb_l;
    float         dub_fb_r;
    float         sr;
} md_chop_t;

void        md_chop_init(md_chop_t *c, float sr);
void        md_chop_set_keys(md_chop_t *c, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
void        md_chop_process(md_chop_t *c, float *io_l, float *io_r, uint32_t frames, float bpm);
const char *md_chop_white_name(uint8_t white_idx);
const char *md_chop_black_name(uint8_t black_idx);
const char *md_chop_group_name(uint8_t grp);
uint8_t     md_track_chop_group(uint8_t trk);
int8_t      md_chop_key_to_white(uint16_t key_id);
int8_t      md_chop_key_to_black(uint16_t key_id);

#ifdef __cplusplus
}
#endif

#endif /* MD_CHOP_H */
