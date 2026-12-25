/* MOONACID v2.0 — 27-Key Live CHOP Performance Remix Engine (100% original C11)
 * 16 White Keys: Beat-Repeat (1/4, 1/8, 1/16, 1/32, 3/16, 1/8T, 1/16T), Reverse (1/4, 1/8),
 *                Half-Time, Tape Stop, Freeze, Gate (1/8, 1/16), Pitch +Oct, Screw -5ST.
 * 11 Black Keys: DJ LPF, DJ HPF, Radio BPF, Dub Echo, 12-Bit Crush, Ring Mod,
 *                Overdrive, Slip Drop, Roll Riser, Random Chop, Wash Hold.
 * Zero heap allocation, zero per-sample float divisions, <1% CPU idle! */
#include "mna/chop.h"
#include <string.h>

static const uint8_t k_chop_white_keys[16] = {
    0u, 2u, 4u, 6u, 7u, 9u, 11u, 12u, 14u, 16u, 18u, 19u, 21u, 23u, 24u, 26u
};
static const uint8_t k_chop_black_keys[11] = {
    1u, 3u, 5u, 8u, 10u, 13u, 15u, 17u, 20u, 22u, 25u
};

static const char *k_white_names[16] = {
    "RPT 1/4",  "RPT 1/8",  "RPT 1/16", "RPT 1/32",
    "RPT 3/16", "RPT 1/8T", "RPT 1/16T","REV 1/4",
    "REV 1/8",  "HALF 0.5", "TAPE STP", "FREEZE",
    "GATE 1/8", "GATE1/16", "OCT +12",  "SCREW-5"
};

static const char *k_black_names[11] = {
    "DJ LPF",   "DJ HPF",   "RADIO BP", "DUB ECHO",
    "12B CRSH", "RING MOD", "OVRDRIV",  "SLIP CUT",
    "RISER",    "RND CHOP", "WASH HLD"
};

int8_t mna_key_to_white_idx(uint16_t key_id)
{
    for (int8_t i = 0; i < 16; ++i) if (k_chop_white_keys[i] == key_id) return i;
    return -1;
}

int8_t mna_key_to_black_idx(uint16_t key_id)
{
    for (int8_t i = 0; i < 11; ++i) if (k_chop_black_keys[i] == key_id) return i;
    return -1;
}

const char *mna_chop_white_name(uint8_t white_idx)
{
    return (white_idx < 16u) ? k_white_names[white_idx] : "NONE";
}

const char *mna_chop_black_name(uint8_t black_idx)
{
    return (black_idx < 11u) ? k_black_names[black_idx] : "NONE";
}

void mna_chop_init(mna_chop_t *c, float sr)
{
    if (!c) return;
    memset(c, 0, sizeof(*c));
    c->sr = (sr > 8000.0f) ? sr : 44118.0f;
    c->active_white = 255u;
    c->active_black = 255u;
    c->prev_white = 255u;
    c->prev_black = 255u;
    c->speed = 1.0f;
    c->rng = 0xAC1DC409u;
    mna_svf_init(&c->dj_l);
    mna_svf_init(&c->dj_r);
}

void mna_chop_set_keys(mna_chop_t *c, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    if (!c) return;
    c->key_mask = key_mask;
    c->active_white = white_idx;
    c->active_black = black_idx;
}

static inline void read_buf_interp(const mna_chop_t *c, float pos, float *out_l, float *out_r)
{
    while (pos < 0.0f) pos += (float)MNA_CHOP_BUF_LEN;
    uint32_t i0 = ((uint32_t)pos) & MNA_CHOP_BUF_MASK;
    uint32_t i1 = (i0 + 1u) & MNA_CHOP_BUF_MASK;
    float frac = pos - (float)(uint32_t)pos;
    float l0 = (float)c->buf_l[i0] * (1.0f / 32767.0f);
    float l1 = (float)c->buf_l[i1] * (1.0f / 32767.0f);
    float r0 = (float)c->buf_r[i0] * (1.0f / 32767.0f);
    float r1 = (float)c->buf_r[i1] * (1.0f / 32767.0f);
    *out_l = l0 + frac * (l1 - l0);
    *out_r = r0 + frac * (r1 - r0);
}

static float white_slice_len(uint8_t w, float beat_samps)
{
    float len = beat_samps * 0.5f;
    switch (w) {
    case 0u: len = beat_samps * 1.00f;   break; /* 1/4 */
    case 1u: len = beat_samps * 0.50f;   break; /* 1/8 */
    case 2u: len = beat_samps * 0.25f;   break; /* 1/16 */
    case 3u: len = beat_samps * 0.125f;  break; /* 1/32 */
    case 4u: len = beat_samps * 0.75f;   break; /* 3/16 */
    case 5u: len = beat_samps * 0.3333f; break; /* 1/8T */
    case 6u: len = beat_samps * 0.1667f; break; /* 1/16T */
    case 7u: len = beat_samps * 1.00f;   break; /* REV 1/4 */
    case 8u: len = beat_samps * 0.50f;   break; /* REV 1/8 */
    case 9u: len = beat_samps * 1.00f;   break; /* HALF 0.5x */
    case 10u:len = beat_samps * 1.00f;   break; /* TAPE STOP */
    case 11u:len = 560.0f;               break; /* FREEZE (~25ms @ 22kHz) */
    case 14u:len = beat_samps * 0.50f;   break; /* OCT +12 */
    case 15u:len = beat_samps * 0.75f;   break; /* SCREW -5ST */
    default: len = beat_samps * 0.50f;   break;
    }
    if (len < 128.0f) len = 128.0f;
    if (len > (float)(MNA_CHOP_BUF_LEN - 256u)) len = (float)(MNA_CHOP_BUF_LEN - 256u);
    return len;
}

void mna_chop_process(mna_chop_t *c, float *io_l, float *io_r, uint32_t frames, float bpm)
{
    if (!c || !io_l || !io_r || frames == 0u) return;

    uint8_t w = c->active_white;
    uint8_t b = c->active_black;
    bool freeze_write = (w < 12u || w == 14u || w == 15u || b == 8u || b == 9u);

    /* 1. Continuously record incoming chop_bus into 2:1 decimated circular buffer */
    if (!freeze_write) {
        for (uint32_t i = 0u; i < frames; ++i) {
            if ((c->decim ^= 1u) == 0u) {
                c->buf_l[c->write_pos] = (int16_t)(mna_clampf(io_l[i], -1.0f, 1.0f) * 32767.0f);
                c->buf_r[c->write_pos] = (int16_t)(mna_clampf(io_r[i], -1.0f, 1.0f) * 32767.0f);
                c->write_pos = (c->write_pos + 1u) & MNA_CHOP_BUF_MASK;
            }
        }
    }

    /* Fast bypass when NO Chop key is held: zero FX CPU, bit-exact original audio! */
    if (w >= 16u && b >= 11u) {
        c->prev_white = 255u;
        c->prev_black = 255u;
        c->hold_samples = 0u;
        return;
    }

    float safe_bpm = mna_clampf(bpm, 60.0f, 180.0f);
    float beat_samps_22k = (60.0f / safe_bpm) * (c->sr * 0.5f);
    float beat_samps_44k = (60.0f / safe_bpm) * c->sr;

    if (w != c->prev_white && w < 16u) {
        c->prev_white = w;
        c->loop_len = white_slice_len(w, beat_samps_22k);
        float back = (float)c->write_pos - c->loop_len;
        while (back < 0.0f) back += (float)MNA_CHOP_BUF_LEN;
        c->loop_start = back;
        c->hold_samples = 0u;
        c->gate_phase = 0u;
        if (w == 7u || w == 8u) {
            c->read_pos = c->loop_len - 2.0f;
            c->speed = -1.0f;
        } else if (w == 9u) {
            c->read_pos = 0.0f;
            c->speed = 0.50f;
        } else if (w == 10u) {
            c->read_pos = 0.0f;
            c->speed = 1.0f;
        } else if (w == 14u) {
            c->read_pos = 0.0f;
            c->speed = 2.0f;
        } else if (w == 15u) {
            c->read_pos = 0.0f;
            c->speed = 0.749f;
        } else {
            c->read_pos = 0.0f;
            c->speed = 1.0f;
        }
    } else if (w >= 16u) {
        c->prev_white = 255u;
    }

    if (b != c->prev_black && b < 11u) {
        c->prev_black = b;
        if (b == 0u)      { mna_svf_set_res(&c->dj_l, 420.0f,  0.52f, c->sr); mna_svf_set_res(&c->dj_r, 420.0f,  0.52f, c->sr); }
        else if (b == 1u) { mna_svf_set_res(&c->dj_l, 1850.0f, 0.48f, c->sr); mna_svf_set_res(&c->dj_r, 1850.0f, 0.48f, c->sr); }
        else if (b == 2u) { mna_svf_set_res(&c->dj_l, 1250.0f, 0.64f, c->sr); mna_svf_set_res(&c->dj_r, 1250.0f, 0.64f, c->sr); }
        else if (b == 10u){ mna_svf_set_res(&c->dj_l, 950.0f,  0.56f, c->sr); mna_svf_set_res(&c->dj_r, 950.0f,  0.56f, c->sr); }
        if ((b == 8u || b == 9u) && w >= 16u) {
            c->loop_len = beat_samps_22k * 0.5f;
            if (c->loop_len > (float)(MNA_CHOP_BUF_LEN - 256u)) c->loop_len = (float)(MNA_CHOP_BUF_LEN - 256u);
            float back = (float)c->write_pos - c->loop_len;
            while (back < 0.0f) back += (float)MNA_CHOP_BUF_LEN;
            c->loop_start = back;
            c->read_pos = 0.0f;
            c->speed = 1.0f;
            c->hold_samples = 0u;
        }
    } else if (b >= 11u) {
        c->prev_black = 255u;
    }

    uint32_t gate_period = (w == 13u) ? (uint32_t)(beat_samps_44k * 0.25f) : (uint32_t)(beat_samps_44k * 0.5f);
    if (gate_period < 64u) gate_period = 64u;
    uint32_t gate_half = gate_period >> 1;
    uint32_t dub_tap = (uint32_t)(beat_samps_22k * 0.75f);
    if (dub_tap < 128u) dub_tap = 128u;
    if (dub_tap >= MNA_CHOP_BUF_LEN - 64u) dub_tap = MNA_CHOP_BUF_LEN - 64u;
    float ring_inc = 210.0f / c->sr;
    float inv_sr_2 = 0.5f;

    for (uint32_t i = 0u; i < frames; ++i) {
        float l = io_l[i];
        float r = io_r[i];

        /* STAGE A: White-key Time / Loop / Repeat / Reverse / Gate / Pitch */
        if (w < 16u) {
            if (w == 12u || w == 13u) {
                float g = (c->gate_phase < gate_half) ? 1.0f : 0.06f;
                if (c->gate_phase < 48u) {
                    g = 0.06f + 0.94f * ((float)c->gate_phase * (1.0f / 48.0f));
                } else if (c->gate_phase >= gate_half && c->gate_phase < gate_half + 48u) {
                    g = 1.0f - 0.94f * ((float)(c->gate_phase - gate_half) * (1.0f / 48.0f));
                }
                l *= g;
                r *= g;
                if (++c->gate_phase >= gate_period) c->gate_phase = 0u;
            } else {
                if (w == 10u) {
                    c->speed *= 0.99975f;
                    if (c->speed < 0.015f) c->speed = 0.0f;
                }
                if (c->speed == 0.0f) {
                    l = 0.0f;
                    r = 0.0f;
                } else {
                    read_buf_interp(c, c->loop_start + c->read_pos, &l, &r);
                    float edge = 1.0f;
                    if (c->read_pos < 32.0f) edge = c->read_pos * (1.0f / 32.0f);
                    else if (c->loop_len - c->read_pos < 32.0f) edge = (c->loop_len - c->read_pos) * (1.0f / 32.0f);
                    if (w == 10u && c->speed < 0.08f) edge *= (c->speed * 12.5f);
                    if (edge < 0.0f) edge = 0.0f;
                    l *= edge;
                    r *= edge;

                    c->read_pos += c->speed * inv_sr_2;
                    if (c->speed > 0.0f && c->read_pos >= c->loop_len) c->read_pos -= c->loop_len;
                    else if (c->speed < 0.0f && c->read_pos < 0.0f) c->read_pos += c->loop_len;
                }
            }
        } else if (b == 8u || b == 9u) {
            float cur_len = c->loop_len;
            if (b == 8u) {
                if (c->hold_samples > (uint32_t)(c->sr * 0.8f)) cur_len = beat_samps_22k * 0.125f;
                else if (c->hold_samples > (uint32_t)(c->sr * 0.4f)) cur_len = beat_samps_22k * 0.25f;
                if (cur_len < 128.0f) cur_len = 128.0f;
            } else if ((c->hold_samples & 4095u) == 0u) {
                uint32_t rv = mna_rng_next(&c->rng);
                c->loop_start = (float)(rv & MNA_CHOP_BUF_MASK);
                c->speed = (rv & 1u) ? 1.0f : -1.0f;
                cur_len = beat_samps_22k * ((rv & 2u) ? 0.25f : 0.5f);
                if (cur_len < 160.0f) cur_len = 160.0f;
                c->loop_len = cur_len;
                c->read_pos = (c->speed < 0.0f) ? (cur_len - 2.0f) : 0.0f;
            }
            read_buf_interp(c, c->loop_start + c->read_pos, &l, &r);
            float bedge = 1.0f;
            if (c->read_pos < 24.0f) bedge = c->read_pos * (1.0f / 24.0f);
            else if (cur_len - c->read_pos < 24.0f) bedge = (cur_len - c->read_pos) * (1.0f / 24.0f);
            if (bedge < 0.0f) bedge = 0.0f;
            l *= bedge;
            r *= bedge;
            c->read_pos += c->speed * inv_sr_2;
            if (c->speed > 0.0f && c->read_pos >= cur_len) c->read_pos = 0.0f;
            else if (c->speed < 0.0f && c->read_pos < 0.0f) c->read_pos = cur_len - 2.0f;
        }

        /* STAGE B: Black-key Momentary DJ / Acid Mangle FX */
        if (b < 11u) {
            switch (b) {
            case 0u: {
                float lp_l, lp_r;
                mna_svf_tick(&c->dj_l, l, &lp_l, NULL, NULL);
                mna_svf_tick(&c->dj_r, r, &lp_r, NULL, NULL);
                l = lp_l; r = lp_r;
                break;
            }
            case 1u: {
                float hp_l, hp_r;
                mna_svf_tick(&c->dj_l, l, NULL, NULL, &hp_l);
                mna_svf_tick(&c->dj_r, r, NULL, NULL, &hp_r);
                l = hp_l; r = hp_r;
                break;
            }
            case 2u: {
                float bp_l, bp_r;
                mna_svf_tick(&c->dj_l, l * 1.4f, NULL, &bp_l, NULL);
                mna_svf_tick(&c->dj_r, r * 1.4f, NULL, &bp_r, NULL);
                l = mna_soft_clip(bp_l * 1.5f); r = mna_soft_clip(bp_r * 1.5f);
                break;
            }
            case 3u: {
                uint32_t rp = (c->write_pos + MNA_CHOP_BUF_LEN - dub_tap) & MNA_CHOP_BUF_MASK;
                float dl = (float)c->buf_l[rp] * (1.0f / 32767.0f);
                float dr = (float)c->buf_r[rp] * (1.0f / 32767.0f);
                c->dub_fb_l = mna_soft_clip(dl * 0.72f + c->dub_fb_r * 0.45f);
                c->dub_fb_r = mna_soft_clip(dr * 0.72f + c->dub_fb_l * 0.45f);
                l = mna_soft_clip(l * 0.75f + c->dub_fb_l * 0.75f);
                r = mna_soft_clip(r * 0.75f + c->dub_fb_r * 0.75f);
                break;
            }
            case 4u: {
                if (++c->crush_cnt >= 5u) {
                    c->crush_cnt = 0u;
                    c->crush_l = (float)((int)(l * 16.0f)) * (1.0f / 16.0f);
                    c->crush_r = (float)((int)(r * 16.0f)) * (1.0f / 16.0f);
                }
                l = c->crush_l; r = c->crush_r;
                break;
            }
            case 5u: {
                float mod = mna_fast_sin_phase(c->ring_ph);
                c->ring_ph += ring_inc;
                if (c->ring_ph >= 1.0f) c->ring_ph -= 1.0f;
                l = l * 0.35f + l * mod * 0.85f;
                r = r * 0.35f + r * mod * 0.85f;
                break;
            }
            case 6u: {
                l = mna_soft_clip(l * 3.4f);
                r = mna_soft_clip(r * 3.4f);
                break;
            }
            case 7u: {
                l = 0.0f;
                r = 0.0f;
                break;
            }
            case 10u: {
                float hp_l, hp_r;
                mna_svf_tick(&c->dj_l, l, NULL, NULL, &hp_l);
                mna_svf_tick(&c->dj_r, r, NULL, NULL, &hp_r);
                uint32_t rp = (c->write_pos + MNA_CHOP_BUF_LEN - (dub_tap >> 1)) & MNA_CHOP_BUF_MASK;
                float dl = (float)c->buf_l[rp] * (1.0f / 32767.0f);
                float dr = (float)c->buf_r[rp] * (1.0f / 32767.0f);
                l = mna_soft_clip(hp_l * 0.70f + dr * 0.65f);
                r = mna_soft_clip(hp_r * 0.70f + dl * 0.65f);
                break;
            }
            default:
                break;
            }
        }

        c->hold_samples++;
        io_l[i] = mna_sanitize(l);
        io_r[i] = mna_sanitize(r);
    }
}
