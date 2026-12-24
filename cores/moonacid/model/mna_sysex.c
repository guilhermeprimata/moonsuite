/* MOONACID v2.0 — 7-Bit MIDI SysEx Project Backup & Restore */
#include "mna/storage.h"
#include <string.h>

/* 7-bit MIDI SysEx framing:
 * [0]    = 0xF0
 * [1]    = 0x7D (non-commercial SysEx ID)
 * [2..4] = 'M','N','A'
 * [5]    = MNA_FORMAT_VERSION (2)
 * [6..]  = 7-bit packed stream (1 MSB byte + up to 7 data bytes) of project + CRC32
 * [last] = 0xF7
 */
size_t mna_sysex_encode_project(const mna_project_t *proj, uint8_t *out_syx, size_t max_len)
{
    if (!proj || !out_syx || max_len < MNA_SYSEX_MAX_BYTES) return 0u;

    const uint8_t *raw = (const uint8_t *)proj;
    const size_t raw_len = sizeof(mna_project_t);
    uint32_t crc = mna_crc32(raw, raw_len);
    uint8_t crc_bytes[4] = {
        (uint8_t)(crc & 0xFFu),
        (uint8_t)((crc >> 8) & 0xFFu),
        (uint8_t)((crc >> 16) & 0xFFu),
        (uint8_t)((crc >> 24) & 0xFFu)
    };

    size_t pos = 0u;
    out_syx[pos++] = 0xF0u;
    out_syx[pos++] = 0x7Du;
    out_syx[pos++] = 'M';
    out_syx[pos++] = 'N';
    out_syx[pos++] = 'A';
    out_syx[pos++] = (uint8_t)MNA_FORMAT_VERSION;

    const size_t total_raw = raw_len + 4u;
    for (size_t i = 0u; i < total_raw; i += 7u) {
        size_t chunk = (total_raw - i < 7u) ? (total_raw - i) : 7u;
        uint8_t msbs = 0u;
        size_t msb_pos = pos++;
        for (size_t j = 0u; j < chunk; ++j) {
            size_t idx = i + j;
            uint8_t b = (idx < raw_len) ? raw[idx] : crc_bytes[idx - raw_len];
            if (b & 0x80u) msbs |= (uint8_t)(1u << j);
            out_syx[pos++] = (uint8_t)(b & 0x7Fu);
        }
        out_syx[msb_pos] = msbs;
    }

    out_syx[pos++] = 0xF7u;
    return pos;
}

bool mna_sysex_decode_project(const uint8_t *syx, size_t len, mna_project_t *out_proj)
{
    if (!syx || !out_proj || len < 8u) return false;
    if (syx[0] != 0xF0u || syx[1] != 0x7Du ||
        syx[2] != 'M' || syx[3] != 'N' || syx[4] != 'A' ||
        syx[5] != (uint8_t)MNA_FORMAT_VERSION || syx[len - 1u] != 0xF7u) {
        return false;
    }

    static mna_project_t tmp;
    uint8_t *dst = (uint8_t *)&tmp;
    const size_t raw_len = sizeof(mna_project_t);
    uint8_t crc_bytes[4] = {0, 0, 0, 0};

    size_t in_pos = 6u;
    size_t out_pos = 0u;
    const size_t total_raw = raw_len + 4u;

    while (in_pos < len - 1u && out_pos < total_raw) {
        uint8_t msbs = syx[in_pos++];
        if (msbs & 0x80u) return false;
        size_t chunk = (total_raw - out_pos < 7u) ? (total_raw - out_pos) : 7u;
        if (in_pos + chunk > len - 1u) return false;
        for (size_t j = 0u; j < chunk; ++j) {
            uint8_t d = syx[in_pos++];
            if (d & 0x80u) return false;
            uint8_t b = (uint8_t)(d | ((msbs & (1u << j)) ? 0x80u : 0x00u));
            if (out_pos < raw_len) dst[out_pos] = b;
            else crc_bytes[out_pos - raw_len] = b;
            out_pos++;
        }
    }

    if (out_pos != total_raw || in_pos != len - 1u) return false;

    uint32_t expected_crc = (uint32_t)crc_bytes[0] |
                            ((uint32_t)crc_bytes[1] << 8) |
                            ((uint32_t)crc_bytes[2] << 16) |
                            ((uint32_t)crc_bytes[3] << 24);
    if (mna_crc32(&tmp, raw_len) != expected_crc) return false;
    if (tmp.magic != MNA_SAVE_MAGIC || tmp.version != MNA_FORMAT_VERSION) return false;

    *out_proj = tmp;
    return true;
}
