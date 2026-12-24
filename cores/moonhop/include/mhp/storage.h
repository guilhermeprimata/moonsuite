#ifndef MHP_STORAGE_H
#define MHP_STORAGE_H

#include "mhp/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mhp_storage_io_t;

typedef enum {
    MHP_STORE_OK = 0,
    MHP_STORE_ERR_IO,
    MHP_STORE_ERR_CRC,
    MHP_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MHP_STORE_ERR_SIZE
} mhp_storage_result_t;

uint32_t mhp_crc32(const void *data, size_t len);

bool                 mhp_storage_load(const mhp_storage_io_t *io, mhp_project_t *out_proj, uint32_t *out_seq_gen);
mhp_storage_result_t mhp_storage_save_ex(const mhp_storage_io_t *io, const mhp_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mhp_sysex_encode(const mhp_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mhp_sysex_decode(const uint8_t *src, size_t src_len, mhp_project_t *out_proj);

#endif /* MHP_STORAGE_H */
