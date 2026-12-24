#include "md/storage.h"
#include <string.h>

static md_project_t g_md_proj_scratch;

bool md_storage_is_foreign_magic(uint32_t magic)
{
    return magic == MD_FOREIGN_MAGIC_ACID || magic == MD_FOREIGN_MAGIC_LOFI;
}

static bool slot_has_foreign_magic(const md_storage_io_t *io, uint32_t slot)
{
    if (!io || !io->read || slot >= io->slot_count) return false;
    uint32_t magic = 0u;
    if (!io->read(slot, 0u, &magic, sizeof(magic))) return false;
    return md_storage_is_foreign_magic(magic);
}

static bool validate_slot(const md_storage_io_t *io, uint32_t slot,
                          md_save_header_t *out_hdr, md_project_t *tmp)
{
    if (!io || !io->read || slot >= io->slot_count) return false;
    md_save_header_t hdr;
    if (!io->read(slot, 0u, &hdr, sizeof(hdr))) return false;
    if (hdr.magic != MD_SAVE_MAGIC) return false;
    if (hdr.format_version != MD_FORMAT_VERSION) return false;
    if (hdr.payload_bytes != sizeof(md_project_t)) return false;
    if (!io->read(slot, (uint32_t)sizeof(hdr), tmp, hdr.payload_bytes)) return false;
    if (md_crc32(tmp, hdr.payload_bytes) != hdr.crc32) return false;
    if (out_hdr) *out_hdr = hdr;
    return true;
}

bool md_storage_load(const md_storage_io_t *io, md_project_t *out_proj, uint32_t *out_active_slot)
{
    if (!io || !out_proj || io->slot_count < 2u) return false;
    md_save_header_t best_hdr;
    bool found = false;
    uint32_t best_slot = 0u;
    for (uint32_t s = 0u; s < 2u; ++s) {
        md_save_header_t hdr;
        if (validate_slot(io, s, &hdr, &g_md_proj_scratch)) {
            if (!found || hdr.seq_gen > best_hdr.seq_gen) {
                best_hdr = hdr;
                best_slot = s;
                *out_proj = g_md_proj_scratch;
                found = true;
            }
        }
    }
    if (found && out_active_slot) *out_active_slot = best_slot;
    return found;
}

md_storage_result_t md_storage_save_ex(const md_storage_io_t *io, const md_project_t *proj)
{
    if (!io || !proj || !io->erase_slot || !io->write || io->slot_count < 2u) {
        return MD_STORE_ERR_INVALID;
    }
    uint32_t active_slot = 0u, next_gen = 1u;
    md_save_header_t hdr0, hdr1;
    bool v0 = validate_slot(io, 0u, &hdr0, &g_md_proj_scratch);
    bool v1 = validate_slot(io, 1u, &hdr1, &g_md_proj_scratch);
    uint32_t target = 0u;
    if (v0 && v1) {
        if (hdr0.seq_gen >= hdr1.seq_gen) { active_slot = 0u; next_gen = hdr0.seq_gen + 1u; }
        else { active_slot = 1u; next_gen = hdr1.seq_gen + 1u; }
        target = 1u - active_slot;
    } else if (v0) { next_gen = hdr0.seq_gen + 1u; target = 1u; }
    else if (v1) { next_gen = hdr1.seq_gen + 1u; target = 0u; }

    if (slot_has_foreign_magic(io, target)) return MD_STORE_ERR_FOREIGN;
    if (!io->erase_slot(target)) return MD_STORE_ERR_IO;
    if (!io->write(target, (uint32_t)sizeof(md_save_header_t), proj, sizeof(*proj))) return MD_STORE_ERR_IO;

    md_save_header_t nh;
    nh.magic = MD_SAVE_MAGIC;
    nh.format_version = MD_FORMAT_VERSION;
    nh.flags = 0u;
    nh.seq_gen = next_gen;
    nh.payload_bytes = (uint32_t)sizeof(*proj);
    nh.crc32 = md_crc32(proj, sizeof(*proj));
    if (!io->write(target, 0u, &nh, sizeof(nh))) return MD_STORE_ERR_IO;

    return validate_slot(io, target, NULL, &g_md_proj_scratch) ? MD_STORE_OK : MD_STORE_ERR_VERIFY;
}

bool md_storage_save(const md_storage_io_t *io, const md_project_t *proj)
{
    return md_storage_save_ex(io, proj) == MD_STORE_OK;
}
