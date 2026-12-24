#ifndef MLF_STORAGE_H
#define MLF_STORAGE_H

#include "mlf/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MLF_SYSEX_MAX_BYTES 8192u

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mlf_storage_io_t;

typedef enum {
    MLF_STORE_OK = 0,
    MLF_STORE_ERR_IO,
    MLF_STORE_ERR_CRC,
    MLF_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonDrum / MoonHop */
    MLF_STORE_ERR_SIZE
} mlf_storage_result_t;

uint32_t mlf_crc32(const void *data, size_t len);

bool                 mlf_storage_load(const mlf_storage_io_t *io, mlf_project_t *out_proj, uint32_t *out_seq_gen);
mlf_storage_result_t mlf_storage_save_ex(const mlf_storage_io_t *io, const mlf_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mlf_sysex_encode(const mlf_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mlf_sysex_decode(const uint8_t *src, size_t src_len, mlf_project_t *out_proj);

#endif /* MLF_STORAGE_H */
