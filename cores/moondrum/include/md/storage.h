#ifndef MD_STORAGE_H
#define MD_STORAGE_H

#include "md/model.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MD_STORE_OK = 0,
    MD_STORE_ERR_INVALID,
    MD_STORE_ERR_FOREIGN,
    MD_STORE_ERR_IO,
    MD_STORE_ERR_VERIFY
} md_storage_result_t;

typedef struct {
    uint32_t magic;
    uint16_t format_version;
    uint16_t flags;
    uint32_t seq_gen;
    uint32_t payload_bytes;
    uint32_t crc32;
} md_save_header_t;

typedef struct {
    bool (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool (*erase_slot)(uint32_t slot);
    bool (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} md_storage_io_t;

#define MD_SYSEX_MAX_BYTES (16u + (((sizeof(md_project_t) + 4u) + 6u) / 7u) * 8u)

uint32_t            md_crc32(const void *data, size_t len);
bool                md_storage_is_foreign_magic(uint32_t magic);
md_storage_result_t md_storage_save_ex(const md_storage_io_t *io, const md_project_t *proj);
bool                md_storage_save(const md_storage_io_t *io, const md_project_t *proj);
bool                md_storage_load(const md_storage_io_t *io, md_project_t *out_proj, uint32_t *out_active_slot);

size_t md_sysex_encode_project(const md_project_t *proj, uint8_t *out_syx, size_t max_len);
bool   md_sysex_decode_project(const uint8_t *syx, size_t len, md_project_t *out_proj);

#ifdef __cplusplus
}
#endif

#endif /* MD_STORAGE_H */
