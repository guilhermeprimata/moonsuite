/* MOONACID v2.0 Atomic A/B Flash Storage (0x097000..0x0B1000, 2x52 KiB)
 * Flash Magic: 'MNAC' (0x43414E4D) | Foreign Guard refuses 'MLFI', 'MLOF', 'MDRM', 'MHOP' */
#include "mna/storage.h"
#include <string.h>

_Static_assert(sizeof(mna_project_t) + sizeof(mna_save_header_t) <= 50000u,
               "mna_project_t exceeds MoonAcid 52 KiB FM-1 isolated Flash slot budget");

static bool validate_slot(const mna_storage_io_t *io, uint32_t slot,
                          mna_save_header_t *out_hdr, mna_project_t *tmp_proj)
{
    if (!io || !io->read || slot >= io->slot_count) return false;
    mna_save_header_t hdr;
    if (!io->read(slot, 0u, &hdr, sizeof(hdr))) return false;
    if (hdr.magic != MNA_SAVE_MAGIC) return false;
    if (hdr.format_version != MNA_FORMAT_VERSION) return false;
    if (hdr.payload_bytes != (uint32_t)sizeof(mna_project_t)) return false;

    if (!io->read(slot, (uint32_t)sizeof(hdr), tmp_proj, hdr.payload_bytes)) {
        return false;
    }
    uint32_t crc = mna_crc32(tmp_proj, hdr.payload_bytes);
    if (crc != hdr.crc32) return false;
    if (tmp_proj->magic != MNA_SAVE_MAGIC || tmp_proj->version != MNA_FORMAT_VERSION) return false;

    if (out_hdr) *out_hdr = hdr;
    return true;
}

static mna_project_t s_storage_tmp;

bool mna_storage_load(const mna_storage_io_t *io, mna_project_t *out_proj, uint32_t *out_active_slot)
{
    if (!io || !out_proj || io->slot_count < 2u) return false;

    mna_save_header_t best_hdr;
    bool found = false;
    uint32_t best_slot = 0u;

    for (uint32_t s = 0u; s < 2u; ++s) {
        mna_save_header_t hdr;
        if (validate_slot(io, s, &hdr, &s_storage_tmp)) {
            if (!found || hdr.seq_gen > best_hdr.seq_gen) {
                best_hdr = hdr;
                best_slot = s;
                *out_proj = s_storage_tmp;
                found = true;
            }
        }
    }

    if (found && out_active_slot) {
        *out_active_slot = best_slot;
    }
    return found;
}

bool mna_storage_is_foreign_magic(uint32_t magic)
{
    return magic == MNA_FOREIGN_MAGIC_LOFI
        || magic == MNA_FOREIGN_MAGIC_MLOF
        || magic == MNA_FOREIGN_MAGIC_DRUM
        || magic == MNA_FOREIGN_MAGIC_MHOP;
}

static bool slot_has_foreign_magic(const mna_storage_io_t *io, uint32_t slot)
{
    if (!io || !io->read || slot >= io->slot_count) return false;
    uint32_t magic = 0u;
    if (!io->read(slot, 0u, &magic, sizeof(magic))) return false;
    return mna_storage_is_foreign_magic(magic);
}

mna_storage_result_t mna_storage_save_ex(const mna_storage_io_t *io, const mna_project_t *proj)
{
    if (!io || !proj || !io->erase_slot || !io->write || io->slot_count < 2u) {
        return MNA_STORE_ERR_INVALID;
    }

    uint32_t active_slot = 0u;
    uint32_t next_gen = 1u;
    mna_save_header_t hdr0, hdr1;
    bool v0 = validate_slot(io, 0u, &hdr0, &s_storage_tmp);
    bool v1 = validate_slot(io, 1u, &hdr1, &s_storage_tmp);

    uint32_t target_slot = 0u;
    if (v0 && v1) {
        if (hdr0.seq_gen >= hdr1.seq_gen) {
            active_slot = 0u;
            next_gen = hdr0.seq_gen + 1u;
        } else {
            active_slot = 1u;
            next_gen = hdr1.seq_gen + 1u;
        }
        target_slot = 1u - active_slot;
    } else if (v0) {
        next_gen = hdr0.seq_gen + 1u;
        target_slot = 1u;
    } else if (v1) {
        next_gen = hdr1.seq_gen + 1u;
        target_slot = 0u;
    }

    /* Foreign-instrument safety guard: NEVER erase another instrument's partition/slot! */
    if (slot_has_foreign_magic(io, target_slot)) {
        return MNA_STORE_ERR_FOREIGN;
    }

    if (!io->erase_slot(target_slot)) return MNA_STORE_ERR_IO;

    /* Atomic A/B commit: write payload first, header last */
    if (!io->write(target_slot, (uint32_t)sizeof(mna_save_header_t), proj, sizeof(*proj))) {
        return MNA_STORE_ERR_IO;
    }

    mna_save_header_t new_hdr;
    new_hdr.magic          = MNA_SAVE_MAGIC;
    new_hdr.format_version = MNA_FORMAT_VERSION;
    new_hdr.flags          = 0u;
    new_hdr.seq_gen        = next_gen;
    new_hdr.payload_bytes  = (uint32_t)sizeof(*proj);
    new_hdr.crc32          = mna_crc32(proj, sizeof(*proj));

    if (!io->write(target_slot, 0u, &new_hdr, sizeof(new_hdr))) {
        return MNA_STORE_ERR_IO;
    }

    return validate_slot(io, target_slot, NULL, &s_storage_tmp) ? MNA_STORE_OK : MNA_STORE_ERR_VERIFY;
}

bool mna_storage_save(const mna_storage_io_t *io, const mna_project_t *proj)
{
    return mna_storage_save_ex(io, proj) == MNA_STORE_OK;
}
