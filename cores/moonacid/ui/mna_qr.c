#include "mna/ui.h"
#include <string.h>

/* 100% original pure C11 ISO/IEC 18004 QR Code encoder:
 * Version 3 (29x29 modules), Error Correction Level L (15 RS parity bytes, up to 53 UTF-8/ASCII bytes).
 * Fits comfortably on 240x240 ST7789 displays and scans cleanly with smartphone cameras. */

#define QR_SZ        29
#define QR_DATA_CW   55
#define QR_EC_CW     15
#define QR_TOTAL_CW  (QR_DATA_CW + QR_EC_CW)

static uint8_t gf_mul(uint8_t a, uint8_t b)
{
    uint8_t r = 0u;
    for (int i = 0; i < 8; ++i) {
        if (b & 1u) r ^= a;
        uint8_t hi = (uint8_t)(a & 0x80u);
        a = (uint8_t)(a << 1);
        if (hi) a ^= 0x1Du; /* x^8 + x^4 + x^3 + x^2 + 1 (0x11D) */
        b >>= 1;
    }
    return r;
}

static void rs_compute_ec(const uint8_t *data, uint8_t *ec)
{
    uint8_t gen[QR_EC_CW + 1];
    memset(gen, 0, sizeof(gen));
    gen[0] = 1u;
    uint8_t root = 1u;
    for (int i = 0; i < QR_EC_CW; ++i) {
        for (int j = i + 1; j >= 1; --j) {
            gen[j] ^= gf_mul(gen[j - 1], root);
        }
        root = gf_mul(root, 2u);
    }

    memset(ec, 0, QR_EC_CW);
    for (int i = 0; i < QR_DATA_CW; ++i) {
        uint8_t factor = (uint8_t)(data[i] ^ ec[0]);
        for (int j = 0; j < QR_EC_CW - 1; ++j) {
            ec[j] = ec[j + 1];
        }
        ec[QR_EC_CW - 1] = 0u;
        for (int j = 0; j < QR_EC_CW; ++j) {
            ec[j] ^= gf_mul(gen[j + 1], factor);
        }
    }
}

static void set_func(uint8_t *m, uint8_t *is_func, int r, int c, uint8_t val)
{
    if (r >= 0 && r < QR_SZ && c >= 0 && c < QR_SZ) {
        m[r * QR_SZ + c] = val;
        is_func[r * QR_SZ + c] = 1u;
    }
}

static void place_finder_with_sep(uint8_t *m, uint8_t *is_func, int r0, int c0)
{
    for (int dr = -1; dr <= 7; ++dr) {
        for (int dc = -1; dc <= 7; ++dc) {
            int r = r0 + dr;
            int c = c0 + dc;
            if (r < 0 || r >= QR_SZ || c < 0 || c >= QR_SZ) continue;
            uint8_t dark = 0u;
            if (dr >= 0 && dr <= 6 && dc >= 0 && dc <= 6) {
                int border = (dr == 0 || dr == 6 || dc == 0 || dc == 6);
                int inner  = (dr >= 2 && dr <= 4 && dc >= 2 && dc <= 4);
                dark = (uint8_t)((border || inner) ? 1u : 0u);
            }
            set_func(m, is_func, r, c, dark);
        }
    }
}

static void place_alignment(uint8_t *m, uint8_t *is_func, int cr, int cc)
{
    for (int dr = -2; dr <= 2; ++dr) {
        for (int dc = -2; dc <= 2; ++dc) {
            int ad = (dr < 0 ? -dr : dr);
            int ac = (dc < 0 ? -dc : dc);
            int dist = (ad > ac) ? ad : ac;
            set_func(m, is_func, cr + dr, cc + dc, (uint8_t)(dist != 1 ? 1u : 0u));
        }
    }
}

static void write_format_bits(uint8_t *m, uint8_t *is_func, int mask)
{
    /* EC Level L = 01 */
    uint32_t data5 = (1u << 3) | ((uint32_t)mask & 7u);
    uint32_t rem = data5 << 10;
    for (int i = 4; i >= 0; --i) {
        if (rem & (1u << (i + 10))) rem ^= (0x537u << i);
    }
    uint32_t fmt = ((data5 << 10) | rem) ^ 0x5412u;

    /* Copy 1 (around top-left finder): MSB bit 14 -> (8,0) .. LSB bit 0 -> (0,8) */
    for (int i = 0; i < 6; ++i) {
        set_func(m, is_func, 8, i, (uint8_t)((fmt >> (14 - i)) & 1u));
    }
    set_func(m, is_func, 8, 7, (uint8_t)((fmt >> 8) & 1u));
    set_func(m, is_func, 8, 8, (uint8_t)((fmt >> 7) & 1u));
    set_func(m, is_func, 7, 8, (uint8_t)((fmt >> 6) & 1u));
    for (int i = 0; i < 6; ++i) {
        set_func(m, is_func, 5 - i, 8, (uint8_t)((fmt >> (5 - i)) & 1u));
    }

    /* Copy 2 (bottom-left & top-right): MSB bit 14 -> (28,8) .. LSB bit 0 -> (8,28) */
    for (int i = 0; i < 7; ++i) {
        set_func(m, is_func, QR_SZ - 1 - i, 8, (uint8_t)((fmt >> (14 - i)) & 1u));
    }
    for (int i = 0; i < 8; ++i) {
        set_func(m, is_func, 8, QR_SZ - 8 + i, (uint8_t)((fmt >> (7 - i)) & 1u));
    }
}

static bool mask_bit(int mask, int r, int c)
{
    switch (mask) {
    case 0: return ((r + c) % 2) == 0;
    case 1: return (r % 2) == 0;
    case 2: return (c % 3) == 0;
    case 3: return ((r + c) % 3) == 0;
    case 4: return (((r / 2) + (c / 3)) % 2) == 0;
    case 5: return (((r * c) % 2) + ((r * c) % 3)) == 0;
    case 6: return ((((r * c) % 2) + ((r * c) % 3)) % 2) == 0;
    default: return ((((r + c) % 2) + ((r * c) % 3)) % 2) == 0;
    }
}

static uint32_t score_matrix(const uint8_t *m)
{
    uint32_t penalty = 0u;
    int dark = 0;
    for (int r = 0; r < QR_SZ; ++r) {
        int run = 1;
        for (int c = 0; c < QR_SZ; ++c) {
            uint8_t v = m[r * QR_SZ + c];
            dark += v;
            if (c > 0) {
                if (v == m[r * QR_SZ + (c - 1)]) {
                    run++;
                    if (run == 5) penalty += 3u;
                    else if (run > 5) penalty += 1u;
                } else {
                    run = 1;
                }
            }
        }
    }
    for (int c = 0; c < QR_SZ; ++c) {
        int run = 1;
        for (int r = 1; r < QR_SZ; ++r) {
            if (m[r * QR_SZ + c] == m[(r - 1) * QR_SZ + c]) {
                run++;
                if (run == 5) penalty += 3u;
                else if (run > 5) penalty += 1u;
            } else {
                run = 1;
            }
        }
    }
    for (int r = 0; r < QR_SZ - 1; ++r) {
        for (int c = 0; c < QR_SZ - 1; ++c) {
            uint8_t v = m[r * QR_SZ + c];
            if (v == m[r * QR_SZ + c + 1] &&
                v == m[(r + 1) * QR_SZ + c] &&
                v == m[(r + 1) * QR_SZ + c + 1]) {
                penalty += 3u;
            }
        }
    }
    int diff = dark * 2 - (QR_SZ * QR_SZ);
    if (diff < 0) diff = -diff;
    penalty += (uint32_t)((diff * 10) / (QR_SZ * QR_SZ)) * 10u;
    return penalty;
}

static void append_bits(uint8_t *buf, int *bit_pos, uint32_t val, int nbits)
{
    for (int i = nbits - 1; i >= 0; --i) {
        if (val & (1u << i)) {
            buf[*bit_pos >> 3] |= (uint8_t)(1u << (7 - (*bit_pos & 7)));
        }
        (*bit_pos)++;
    }
}

int mna_qr_encode(const char *text, uint8_t out_modules[29 * 29])
{
    if (!text || !out_modules) return 0;

    size_t len = strlen(text);
    if (len > 53u) len = 53u; /* Version 3-L byte-mode capacity = 53 bytes */

    uint8_t cw[QR_TOTAL_CW];
    memset(cw, 0, sizeof(cw));

    int bp = 0;
    append_bits(cw, &bp, 0x4u, 4);           /* Byte mode indicator */
    append_bits(cw, &bp, (uint32_t)len, 8);  /* Character count */
    for (size_t i = 0; i < len; ++i) {
        append_bits(cw, &bp, (uint8_t)text[i], 8);
    }
    int rem_bits = (QR_DATA_CW * 8) - bp;
    append_bits(cw, &bp, 0u, rem_bits < 4 ? rem_bits : 4); /* Terminator */
    while ((bp & 7) != 0) {
        append_bits(cw, &bp, 0u, 1);
    }
    int byte_pos = bp >> 3;
    uint8_t pad = 0xECu;
    while (byte_pos < QR_DATA_CW) {
        cw[byte_pos++] = pad;
        pad = (pad == 0xECu) ? 0x11u : 0xECu;
    }

    rs_compute_ec(cw, &cw[QR_DATA_CW]);

    uint8_t base[QR_SZ * QR_SZ];
    uint8_t is_func[QR_SZ * QR_SZ];
    memset(base, 0, sizeof(base));
    memset(is_func, 0, sizeof(is_func));

    place_finder_with_sep(base, is_func, 0, 0);
    place_finder_with_sep(base, is_func, 0, QR_SZ - 7);
    place_finder_with_sep(base, is_func, QR_SZ - 7, 0);
    place_alignment(base, is_func, 22, 22);

    for (int i = 8; i < QR_SZ - 8; ++i) {
        uint8_t v = (uint8_t)((i & 1) == 0 ? 1u : 0u);
        set_func(base, is_func, 6, i, v);
        set_func(base, is_func, i, 6, v);
    }
    set_func(base, is_func, 21, 8, 1u); /* Mandatory dark module (4*V + 9, 8) */
    write_format_bits(base, is_func, 0); /* Reserve format cells */

    /* Place data + EC bits in standard zig-zag order */
    int bit_idx = 0;
    int dir = -1;
    for (int right = QR_SZ - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;
        for (int step = 0; step < QR_SZ; ++step) {
            int r = (dir < 0) ? (QR_SZ - 1 - step) : step;
            for (int dx = 0; dx < 2; ++dx) {
                int c = right - dx;
                if (!is_func[r * QR_SZ + c]) {
                    uint8_t b = 0u;
                    if (bit_idx < QR_TOTAL_CW * 8) {
                        b = (uint8_t)((cw[bit_idx >> 3] >> (7 - (bit_idx & 7))) & 1u);
                    }
                    base[r * QR_SZ + c] = b;
                    bit_idx++;
                }
            }
        }
        dir = -dir;
    }

    /* Evaluate all 8 standard masks and pick the lowest penalty */
    uint32_t best_pen = 0xFFFFFFFFu;
    int best_mask = 0;
    uint8_t cand[QR_SZ * QR_SZ];
    for (int m = 0; m < 8; ++m) {
        memcpy(cand, base, sizeof(cand));
        for (int r = 0; r < QR_SZ; ++r) {
            for (int c = 0; c < QR_SZ; ++c) {
                if (!is_func[r * QR_SZ + c] && mask_bit(m, r, c)) {
                    cand[r * QR_SZ + c] ^= 1u;
                }
            }
        }
        write_format_bits(cand, is_func, m);
        uint32_t pen = score_matrix(cand);
        if (pen < best_pen) {
            best_pen = pen;
            best_mask = m;
            memcpy(out_modules, cand, sizeof(cand));
        }
    }
    (void)best_mask;
    return QR_SZ;
}
