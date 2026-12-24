#ifndef MNA_STORAGE_H
#define MNA_STORAGE_H

#include "mna/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MNA_STORE_OK = 0,
    MNA_STORE_ERR_INVALID,
    MNA_STORE_ERR_FOREIGN,
    MNA_STORE_ERR_IO,
    MNA_STORE_ERR_VERIFY
} mna_storage_result_t;

typedef struct {
    uint32_t magic;
    uint16_t format_version;
    uint16_t flags;
    uint32_t seq_gen;
    uint32_t payload_bytes;
    uint32_t crc32;
} mna_save_header_t;

typedef struct {
    bool (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool (*erase_slot)(uint32_t slot);
    bool (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mna_storage_io_t;

uint32_t mna_crc32(const void *data, size_t len);
bool     mna_storage_is_foreign_magic(uint32_t magic);

mna_storage_result_t mna_storage_save_ex(const mna_storage_io_t *io, const mna_project_t *proj);
bool mna_storage_save(const mna_storage_io_t *io, const mna_project_t *proj);
bool mna_storage_load(const mna_storage_io_t *io, mna_project_t *out_proj, uint32_t *out_active_slot);

/* 7-bit MIDI SysEx backup/restore: F0 7D 'M' 'N' 'A' <ver> <7-bit packed payload+crc32> F7 */
#define MNA_SYSEX_MAX_BYTES (((sizeof(mna_project_t) + 4u) * 8u + 6u) / 7u + 16u)

size_t mna_sysex_encode_project(const mna_project_t *proj, uint8_t *out_syx, size_t max_len);
bool   mna_sysex_decode_project(const uint8_t *syx, size_t len, mna_project_t *out_proj);

#ifdef __cplusplus
}
#endif

#endif /* MNA_STORAGE_H */
