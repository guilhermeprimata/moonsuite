#include "md/storage.h"
#include <string.h>

size_t md_sysex_encode_project(const md_project_t *proj, uint8_t *out_syx, size_t max_len)
{
    if (!proj || !out_syx || max_len < MD_SYSEX_MAX_BYTES) return 0u;
    const uint8_t *raw = (const uint8_t *)proj;
    const size_t raw_len = sizeof(md_project_t);
    uint32_t crc = md_crc32(raw, raw_len);
    uint8_t cb[4] = {
        (uint8_t)(crc & 0xFFu), (uint8_t)((crc >> 8) & 0xFFu),
        (uint8_t)((crc >> 16) & 0xFFu), (uint8_t)((crc >> 24) & 0xFFu)
    };
    size_t pos = 0u;
    out_syx[pos++] = 0xF0u;
    out_syx[pos++] = 0x7Du;
    out_syx[pos++] = 'M';
    out_syx[pos++] = 'D';
    out_syx[pos++] = 'R';
    out_syx[pos++] = 0x01u;
    const size_t total = raw_len + 4u;
    for (size_t i = 0u; i < total; i += 7u) {
        size_t chunk = (total - i < 7u) ? (total - i) : 7u;
        uint8_t msbs = 0u;
        size_t mpos = pos++;
        for (size_t j = 0u; j < chunk; ++j) {
            size_t idx = i + j;
            uint8_t b = (idx < raw_len) ? raw[idx] : cb[idx - raw_len];
            if (b & 0x80u) msbs |= (uint8_t)(1u << j);
            out_syx[pos++] = (uint8_t)(b & 0x7Fu);
        }
        out_syx[mpos] = msbs;
    }
    out_syx[pos++] = 0xF7u;
    return pos;
}

bool md_sysex_decode_project(const uint8_t *syx, size_t len, md_project_t *out_proj)
{
    if (!syx || !out_proj || len < 8u) return false;
    if (syx[0] != 0xF0u || syx[1] != 0x7Du ||
        syx[2] != 'M' || syx[3] != 'D' || syx[4] != 'R' ||
        syx[5] != 0x01u || syx[len - 1u] != 0xF7u) return false;

    static md_project_t tmp;
    uint8_t *dst = (uint8_t *)&tmp;
    const size_t raw_len = sizeof(md_project_t);
    const size_t total = raw_len + 4u;
    uint8_t cb[4] = {0, 0, 0, 0};
    size_t in_pos = 6u, out_pos = 0u;
    while (in_pos < len - 1u && out_pos < total) {
        uint8_t msbs = syx[in_pos++];
        if (msbs & 0x80u) return false;
        size_t chunk = (total - out_pos < 7u) ? (total - out_pos) : 7u;
        if (in_pos + chunk > len - 1u) return false;
        for (size_t j = 0u; j < chunk; ++j) {
            uint8_t d = syx[in_pos++];
            if (d & 0x80u) return false;
            uint8_t b = (uint8_t)(d | ((msbs & (1u << j)) ? 0x80u : 0x00u));
            if (out_pos < raw_len) dst[out_pos] = b;
            else cb[out_pos - raw_len] = b;
            out_pos++;
        }
    }
    if (out_pos != total || in_pos != len - 1u) return false;
    uint32_t expected = (uint32_t)cb[0] | ((uint32_t)cb[1] << 8) | ((uint32_t)cb[2] << 16) | ((uint32_t)cb[3] << 24);
    if (md_crc32(&tmp, raw_len) != expected) return false;
    if (tmp.magic != MD_SAVE_MAGIC || tmp.format_version != MD_FORMAT_VERSION) return false;
    *out_proj = tmp;
    return true;
}
