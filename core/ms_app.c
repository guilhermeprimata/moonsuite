#include "ms/ms_app.h"
#include "ms_hal.h"
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define MS_BARRIER() __asm__ volatile("" ::: "memory")
#else
#define MS_BARRIER() do {} while (0)
#endif

typedef struct {
    uint32_t base;
    uint32_t slot_size;
} ms_part_t;

static const ms_part_t k_parts[MS_SLOT_COUNT] = {
    { MS_FL_ACID_BASE, MS_FL_ACID_SLOT },
    { MS_FL_LOFI_BASE, MS_FL_LOFI_SLOT },
    { MS_FL_DRUM_BASE, MS_FL_DRUM_SLOT },
    { MS_FL_HOP_BASE,  MS_FL_HOP_SLOT  }
};

static bool part_read(ms_slot_id_t s, uint32_t slot, uint32_t off, void *dst, size_t len)
{
    if (slot >= 2u || !dst || off + len > k_parts[s].slot_size) return false;
    return ms_hal_flash_read(k_parts[s].base + slot * k_parts[s].slot_size + off, dst, len);
}

static bool part_erase(ms_slot_id_t s, uint32_t slot)
{
    if (slot >= 2u) return false;
    uint32_t addr = k_parts[s].base + slot * k_parts[s].slot_size;
    for (uint32_t off = 0u; off < k_parts[s].slot_size; off += 4096u) {
        if (!ms_hal_flash_erase4k(addr + off)) return false;
    }
    return true;
}

static bool part_write(ms_slot_id_t s, uint32_t slot, uint32_t off, const void *src, size_t len)
{
    if (slot >= 2u || !src || off + len > k_parts[s].slot_size) return false;
    return ms_hal_flash_write(k_parts[s].base + slot * k_parts[s].slot_size + off, src, len);
}

#define DEFINE_SLOT_IO(NAME, SLOT_ENUM) \
    static bool NAME##_read(uint32_t slot, uint32_t off, void *dst, size_t len) \
        { return part_read((SLOT_ENUM), slot, off, dst, len); } \
    static bool NAME##_erase(uint32_t slot) \
        { return part_erase((SLOT_ENUM), slot); } \
    static bool NAME##_write(uint32_t slot, uint32_t off, const void *src, size_t len) \
        { return part_write((SLOT_ENUM), slot, off, src, len); }

DEFINE_SLOT_IO(io_acid, MS_SLOT_ACID)
DEFINE_SLOT_IO(io_lofi, MS_SLOT_LOFI)
DEFINE_SLOT_IO(io_drum, MS_SLOT_DRUM)
DEFINE_SLOT_IO(io_hop,  MS_SLOT_HOP)

static uint32_t meta_crc(const ms_meta_t *m)
{
    return mna_crc32(m, offsetof(ms_meta_t, crc32));
}

bool ms_app_meta_load(ms_meta_t *out_meta)
{
    if (!out_meta) return false;
    ms_meta_t m;
    if (!ms_hal_flash_read(MS_FL_META_BASE, &m, sizeof(m))) return false;
    if (m.magic != MS_META_MAGIC || m.version != MS_META_VERSION) return false;
    if (m.last_instrument >= MS_SLOT_COUNT) return false;
    if (m.crc32 != meta_crc(&m)) return false;
    *out_meta = m;
    return true;
}

bool ms_app_meta_save(const ms_meta_t *meta)
{
    if (!meta) return false;
    ms_meta_t m = *meta;
    m.magic = MS_META_MAGIC;
    m.version = MS_META_VERSION;
    if (m.last_instrument >= MS_SLOT_COUNT) m.last_instrument = 0u;
    m.crc32 = meta_crc(&m);
    if (!ms_hal_flash_erase4k(MS_FL_META_BASE)) return false;
    return ms_hal_flash_write(MS_FL_META_BASE, &m, sizeof(m));
}

static uint32_t active_dirty_token(const ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_ACID: return app->eng.acid.dirty_gen;
    case MS_SLOT_LOFI: return app->eng.lofi.dirty_gen;
    case MS_SLOT_DRUM: return md_crc32(&app->eng.drum.project, sizeof(app->eng.drum.project));
    case MS_SLOT_HOP:  return app->eng.hop.dirty_gen;
    default: return 0u;
    }
}

static bool active_is_playing(const ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_ACID: return app->eng.acid.seq.playing;
    case MS_SLOT_LOFI: return app->eng.lofi.seq.playing;
    case MS_SLOT_DRUM: return app->eng.drum.seq.running;
    case MS_SLOT_HOP:  return app->eng.hop.seq.playing;
    default: return false;
    }
}

static bool active_manual_save_req(ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_ACID: return app->ui.acid.manual_save_req;
    case MS_SLOT_LOFI: return app->ui.lofi.manual_save_req;
    case MS_SLOT_HOP:  return app->ui.hop.manual_save_req;
    default: return false;
    }
}

static void clear_manual_save_req(ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_ACID: app->ui.acid.manual_save_req = false; app->ui.acid.needs_full_redraw = true; break;
    case MS_SLOT_LOFI: app->ui.lofi.manual_save_req = false; app->ui.lofi.needs_full_redraw = true; break;
    case MS_SLOT_HOP:  app->ui.hop.manual_save_req = false;  app->ui.hop.needs_full_redraw = true;  break;
    case MS_SLOT_DRUM: app->ui.drum.needs_full_redraw = true; break;
    default: break;
    }
}

bool ms_app_save_active(ms_app_t *app)
{
    if (!app || app->mode != MS_MODE_APP) return false;
    bool ok = false;
    switch (app->active_slot) {
    case MS_SLOT_ACID: {
        mna_storage_io_t io = { io_acid_read, io_acid_erase, io_acid_write, 2u };
        mna_storage_result_t r = mna_storage_save_ex(&io, &app->eng.acid.project);
        ok = (r == MNA_STORE_OK || r == MNA_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_LOFI: {
        mlf_storage_io_t io = { io_lofi_read, io_lofi_erase, io_lofi_write, 2u };
        mlf_storage_result_t r = mlf_storage_save_ex(&io, &app->eng.lofi.project);
        ok = (r == MLF_STORE_OK || r == MLF_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_DRUM: {
        md_storage_io_t io = { io_drum_read, io_drum_erase, io_drum_write, 2u };
        md_storage_result_t r = md_storage_save_ex(&io, &app->eng.drum.project);
        ok = (r == MD_STORE_OK || r == MD_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_HOP: {
        mhp_storage_io_t io = { io_hop_read, io_hop_erase, io_hop_write, 2u };
        mhp_storage_result_t r = mhp_storage_save_ex(&io, &app->eng.hop.project);
        ok = (r == MHP_STORE_OK || r == MHP_STORE_ERR_FOREIGN);
        break;
    }
    default: break;
    }
    clear_manual_save_req(app);
    if (ok) {
        app->saved_gen = active_dirty_token(app);
    }
    return ok;
}

void ms_app_enter_launcher(ms_app_t *app)
{
    if (!app) return;
    ms_hal_audio_set_muted(true);
    MS_BARRIER();

    if (app->mode == MS_MODE_APP) {
        if (active_dirty_token(app) != app->saved_gen) {
            (void)ms_app_save_active(app);
        }
    }

    app->mode = MS_MODE_LAUNCHER;
    app->btn_home_down = false;
    app->btn_glo_down = false;
    app->combo_hold_ms = 0u;
    ms_launcher_init(&app->launcher, app->fb, (uint8_t)app->active_slot);
}

void ms_app_launch_slot(ms_app_t *app, ms_slot_id_t slot)
{
    if (!app || slot >= MS_SLOT_COUNT) return;

    ms_hal_audio_set_muted(true);
    MS_BARRIER();

    if (app->mode == MS_MODE_APP && active_dirty_token(app) != app->saved_gen) {
        (void)ms_app_save_active(app);
    }

    app->active_slot = slot;
    if (!app->meta_valid || app->meta.last_instrument != (uint8_t)slot) {
        app->meta.last_instrument = (uint8_t)slot;
        app->meta.boot_to_launcher = 1u;
        app->meta.seq_gen++;
        app->meta_valid = ms_app_meta_save(&app->meta);
    }

    memset(&app->eng, 0, sizeof(app->eng));
    memset(&app->ui, 0, sizeof(app->ui));

    switch (slot) {
    case MS_SLOT_ACID: {
        mna_engine_init(&app->eng.acid, app->sample_rate);
        mna_storage_io_t io = { io_acid_read, io_acid_erase, io_acid_write, 2u };
        if (mna_storage_load(&io, &app->eng.acid.project, NULL)) {
            mna_analyze_harmony(&app->eng.acid.project, &app->eng.acid.harmony);
            mna_engine_sync_params(&app->eng.acid);
        }
        mna_ui_init(&app->ui.acid, app->fb);
        mna_ui_set_page(&app->ui.acid, MNA_PAGE_MIXER);
        break;
    }
    case MS_SLOT_LOFI: {
        mlf_engine_init(&app->eng.lofi, app->sample_rate);
        mlf_storage_io_t io = { io_lofi_read, io_lofi_erase, io_lofi_write, 2u };
        if (mlf_storage_load(&io, &app->eng.lofi.project, NULL)) {
            mlf_analyze_harmony(&app->eng.lofi.project, &app->eng.lofi.harmony);
            mlf_engine_sync_params(&app->eng.lofi);
        }
        mlf_ui_init(&app->ui.lofi, app->fb);
        mlf_ui_set_page(&app->ui.lofi, MLF_PAGE_MIXER);
        break;
    }
    case MS_SLOT_DRUM: {
        md_engine_init(&app->eng.drum, app->sample_rate);
        md_storage_io_t io = { io_drum_read, io_drum_erase, io_drum_write, 2u };
        (void)md_storage_load(&io, &app->eng.drum.project, NULL);
        md_engine_sync_params(&app->eng.drum);
        md_ui_init(&app->ui.drum, app->fb);
        md_ui_set_page(&app->ui.drum, MD_PAGE_STYLE);
        break;
    }
    case MS_SLOT_HOP: {
        mhp_engine_init(&app->eng.hop, app->sample_rate);
        mhp_storage_io_t io = { io_hop_read, io_hop_erase, io_hop_write, 2u };
        if (mhp_storage_load(&io, &app->eng.hop.project, NULL)) {
            mhp_analyze_harmony(&app->eng.hop.project, &app->eng.hop.harmony);
            mhp_engine_sync_params(&app->eng.hop);
        }
        mhp_ui_init(&app->ui.hop, app->fb);
        app->ui.hop.page = MHP_PAGE_MIXER;
        app->ui.hop.needs_full_redraw = true;
        break;
    }
    default: break;
    }

    app->saved_gen = active_dirty_token(app);
    app->last_edit_us = ms_hal_time_us();
    app->btn_home_down = false;
    app->btn_glo_down = false;
    app->combo_hold_ms = 0u;
    app->combo_fired = false;
    app->launcher.active = false;
    app->mode = MS_MODE_APP;

    MS_BARRIER();
    ms_hal_audio_set_muted(false);
}

void ms_app_init(ms_app_t *app, uint16_t *fb, uint32_t sample_rate)
{
    memset(app, 0, sizeof(*app));
    app->fb = fb;
    app->sample_rate = sample_rate;
    app->active_slot = MS_SLOT_ACID;

    if (ms_app_meta_load(&app->meta)) {
        app->meta_valid = true;
        app->active_slot = (ms_slot_id_t)app->meta.last_instrument;
    } else {
        app->meta.magic = MS_META_MAGIC;
        app->meta.version = MS_META_VERSION;
        app->meta.last_instrument = 0u;
        app->meta.boot_to_launcher = 1u;
        app->meta.seq_gen = 1u;
        app->meta_valid = false;
    }

    /* Always boot into the 2x2 Launcher with last_instrument highlighted */
    ms_app_enter_launcher(app);
}

void ms_app_audio_process(ms_app_t *app, float *out_lr, uint32_t frames)
{
    if (!app || app->mode != MS_MODE_APP) {
        memset(out_lr, 0, (size_t)frames * 2u * sizeof(float));
        return;
    }
    switch (app->active_slot) {
    case MS_SLOT_ACID: mna_engine_process(&app->eng.acid, out_lr, frames); break;
    case MS_SLOT_LOFI: mlf_engine_process(&app->eng.lofi, out_lr, frames); break;
    case MS_SLOT_DRUM: md_engine_process(&app->eng.drum,  out_lr, frames); break;
    case MS_SLOT_HOP:  mhp_engine_process(&app->eng.hop,  out_lr, frames); break;
    default: memset(out_lr, 0, (size_t)frames * 2u * sizeof(float)); break;
    }
}

void ms_app_service(ms_app_t *app, uint32_t dt_ms, uint32_t now_us)
{
    if (!app) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        ms_launcher_service(&app->launcher, dt_ms);
        return;
    }

    if (app->btn_home_down && app->btn_glo_down && !app->combo_fired) {
        app->combo_hold_ms += dt_ms;
        if (app->combo_hold_ms >= 500u) {
            app->combo_fired = true;
            ms_app_enter_launcher(app);
            return;
        }
    }

    switch (app->active_slot) {
    case MS_SLOT_ACID: mna_ui_service(&app->ui.acid, &app->eng.acid, dt_ms); break;
    case MS_SLOT_LOFI: mlf_ui_service(&app->ui.lofi, &app->eng.lofi, dt_ms); break;
    case MS_SLOT_DRUM: md_ui_service(&app->ui.drum,  &app->eng.drum, dt_ms); break;
    case MS_SLOT_HOP:  mhp_ui_service(&app->ui.hop,  &app->eng.hop,  dt_ms); break;
    default: break;
    }

    uint32_t cur_gen = active_dirty_token(app);
    if (cur_gen != app->saved_gen) {
        if (app->last_edit_us == 0u) app->last_edit_us = now_us;
    }
    if (active_manual_save_req(app) ||
        (!active_is_playing(app) && cur_gen != app->saved_gen &&
         (now_us - app->last_edit_us >= 2000000u))) {
        (void)ms_app_save_active(app);
        app->last_edit_us = now_us;
    }
}

void ms_app_on_button(ms_app_t *app, uint16_t btn_id, bool pressed)
{
    if (!app) return;

    if (btn_id == 8u) {
        app->btn_home_down = pressed;
        if (!pressed) { app->combo_hold_ms = 0u; app->combo_fired = false; }
    } else if (btn_id == 7u) {
        app->btn_glo_down = pressed;
        if (!pressed) { app->combo_hold_ms = 0u; app->combo_fired = false; }
    }
    if (app->btn_home_down && app->btn_glo_down && pressed) {
        app->combo_hold_ms = 0u;
        app->combo_fired = false;
    }

    if (app->mode == MS_MODE_LAUNCHER) {
        if (!pressed) return;
        if (btn_id == 12u || btn_id == 8u || btn_id == 1u || btn_id == 13u) {
            ms_app_launch_slot(app, (ms_slot_id_t)app->launcher.selected);
            return;
        }
        if (btn_id >= 3u && btn_id <= 6u) {
            uint8_t idx = (uint8_t)(btn_id - 3u);
            if (app->launcher.selected == idx) {
                ms_app_launch_slot(app, (ms_slot_id_t)idx);
            } else {
                app->launcher.selected = idx;
                app->launcher.needs_redraw = true;
            }
        }
        return;
    }

    static const uint16_t k_md_btn_map[14] = {
        9u, 3u, 22u, 23u, 24u, 25u, 26u, 27u, 28u, 29u, 30u, 31u, 0u, 33u
    };

    switch (app->active_slot) {
    case MS_SLOT_ACID: mna_ui_on_button(&app->ui.acid, &app->eng.acid, btn_id, pressed); break;
    case MS_SLOT_LOFI: mlf_ui_on_button(&app->ui.lofi, &app->eng.lofi, btn_id, pressed); break;
    case MS_SLOT_DRUM:
        if (btn_id < 14u) {
            md_ui_on_button(&app->ui.drum, &app->eng.drum, k_md_btn_map[btn_id], pressed);
        }
        break;
    case MS_SLOT_HOP:  mhp_ui_on_button(&app->ui.hop,  &app->eng.hop,  btn_id, pressed); break;
    default: break;
    }
    app->last_edit_us = ms_hal_time_us();
}

void ms_app_on_key(ms_app_t *app, uint16_t key_id, bool pressed)
{
    if (!app) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        if (pressed && key_id < MS_SLOT_COUNT) {
            ms_app_launch_slot(app, (ms_slot_id_t)key_id);
        }
        return;
    }

    switch (app->active_slot) {
    case MS_SLOT_ACID: mna_ui_on_key(&app->ui.acid, &app->eng.acid, key_id, pressed); break;
    case MS_SLOT_LOFI: mlf_ui_on_key(&app->ui.lofi, &app->eng.lofi, key_id, pressed); break;
    case MS_SLOT_DRUM: md_ui_on_key(&app->ui.drum,  &app->eng.drum, key_id, pressed); break;
    case MS_SLOT_HOP:  mhp_ui_on_key(&app->ui.hop,  &app->eng.hop,  key_id, pressed); break;
    default: break;
    }
    app->last_edit_us = ms_hal_time_us();
}

void ms_app_on_encoder(ms_app_t *app, uint16_t enc_id, int16_t delta)
{
    if (!app || delta == 0) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        int32_t s = (int32_t)app->launcher.selected + ((delta > 0) ? 1 : -1);
        app->launcher.selected = (uint8_t)((s + 4) & 3);
        app->launcher.needs_redraw = true;
        return;
    }

    switch (app->active_slot) {
    case MS_SLOT_ACID: mna_ui_on_encoder(&app->ui.acid, &app->eng.acid, enc_id, delta); break;
    case MS_SLOT_LOFI: mlf_ui_on_encoder(&app->ui.lofi, &app->eng.lofi, enc_id, delta); break;
    case MS_SLOT_DRUM: md_ui_on_encoder(&app->ui.drum,  &app->eng.drum, enc_id, delta); break;
    case MS_SLOT_HOP:  mhp_ui_on_encoder(&app->ui.hop,  &app->eng.hop,  enc_id, delta); break;
    default: break;
    }
    app->last_edit_us = ms_hal_time_us();
}

void ms_app_on_midi_byte(ms_app_t *app, uint8_t byte)
{
    if (!app || app->mode != MS_MODE_APP) return;
    switch (app->active_slot) {
    case MS_SLOT_ACID: (void)mna_engine_post_midi_byte(&app->eng.acid, byte); break;
    case MS_SLOT_LOFI: (void)mlf_engine_post_midi_byte(&app->eng.lofi, byte); break;
    case MS_SLOT_DRUM: (void)md_engine_post_midi_byte(&app->eng.drum,  byte); break;
    case MS_SLOT_HOP:  (void)mhp_engine_post_midi_byte(&app->eng.hop,  byte); break;
    default: break;
    }
}

void ms_app_on_midi_panic(ms_app_t *app)
{
    if (!app || app->mode != MS_MODE_APP) return;
    switch (app->active_slot) {
    case MS_SLOT_ACID: (void)mna_engine_post_midi_panic(&app->eng.acid); break;
    case MS_SLOT_LOFI: (void)mlf_engine_post_panic(&app->eng.lofi);      break;
    case MS_SLOT_DRUM: (void)md_engine_post_midi_panic(&app->eng.drum);  break;
    case MS_SLOT_HOP:  (void)mhp_engine_post_panic(&app->eng.hop);       break;
    default: break;
    }
}

size_t ms_app_pop_midi_tx(ms_app_t *app, uint8_t *buf, size_t cap)
{
    if (!app || app->mode != MS_MODE_APP) return 0u;
    switch (app->active_slot) {
    case MS_SLOT_ACID: return mna_engine_pop_midi_tx(&app->eng.acid, buf, cap);
    case MS_SLOT_LOFI: return mlf_engine_pop_midi_tx(&app->eng.lofi, buf, cap);
    case MS_SLOT_DRUM: return md_engine_pop_midi_tx(&app->eng.drum,  buf, cap);
    case MS_SLOT_HOP:  return mhp_engine_pop_midi_tx(&app->eng.hop,  buf, cap);
    default: return 0u;
    }
}

void ms_app_update_leds(const ms_app_t *app)
{
    if (!app) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        for (uint16_t b = 0u; b < 14u; ++b) {
            uint8_t lvl = 1u;
            if (b == (uint16_t)(3u + app->launcher.selected) || b == 12u || b == 8u) lvl = 3u;
            ms_hal_led_set_level(b, lvl);
        }
        for (uint16_t k = 0u; k < 27u; ++k) {
            uint8_t lvl = (k < 4u) ? ((k == app->launcher.selected) ? 3u : 1u) : 0u;
            ms_hal_led_set_level((uint16_t)(14u + k), lvl);
        }
        return;
    }

    switch (app->active_slot) {
    case MS_SLOT_ACID:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mna_ui_btn_led(&app->ui.acid, &app->eng.acid, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mna_ui_key_led(&app->ui.acid, &app->eng.acid, k));
        break;
    case MS_SLOT_LOFI:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mlf_ui_btn_led(&app->ui.lofi, &app->eng.lofi, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mlf_ui_key_led(&app->ui.lofi, &app->eng.lofi, k));
        break;
    case MS_SLOT_DRUM:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, md_ui_btn_led(&app->ui.drum, &app->eng.drum, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), md_ui_key_led(&app->ui.drum, &app->eng.drum, k));
        break;
    case MS_SLOT_HOP:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mhp_ui_btn_led(&app->ui.hop, &app->eng.hop, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mhp_ui_key_led(&app->ui.hop, &app->eng.hop, k));
        break;
    default: break;
    }
}

bool ms_app_render(ms_app_t *app, uint16_t *dx0, uint16_t *dy0, uint16_t *dw, uint16_t *dh)
{
    if (!app) return false;
    if (app->mode == MS_MODE_LAUNCHER) {
        ms_launcher_render(&app->launcher, &app->meta);
        if (!app->launcher.dirty) return false;
        *dx0 = 0u; *dy0 = 0u; *dw = MS_DISP_W; *dh = MS_DISP_H;
        app->launcher.dirty = false;
        return true;
    }

    switch (app->active_slot) {
    case MS_SLOT_ACID:
        mna_ui_render(&app->ui.acid, &app->eng.acid);
        if (!app->ui.acid.gfx.dirty) return false;
        *dx0 = app->ui.acid.gfx.dx0; *dy0 = app->ui.acid.gfx.dy0;
        *dw = (uint16_t)(app->ui.acid.gfx.dx1 - app->ui.acid.gfx.dx0);
        *dh = (uint16_t)(app->ui.acid.gfx.dy1 - app->ui.acid.gfx.dy0);
        mna_gfx_clear_dirty(&app->ui.acid.gfx);
        return true;
    case MS_SLOT_LOFI:
        mlf_ui_render(&app->ui.lofi, &app->eng.lofi);
        if (!app->ui.lofi.gfx.dirty) return false;
        *dx0 = app->ui.lofi.gfx.dx0; *dy0 = app->ui.lofi.gfx.dy0;
        *dw = (uint16_t)(app->ui.lofi.gfx.dx1 - app->ui.lofi.gfx.dx0);
        *dh = (uint16_t)(app->ui.lofi.gfx.dy1 - app->ui.lofi.gfx.dy0);
        mlf_gfx_clear_dirty(&app->ui.lofi.gfx);
        return true;
    case MS_SLOT_DRUM:
        md_ui_render(&app->ui.drum, &app->eng.drum);
        if (!app->ui.drum.gfx.dirty) return false;
        *dx0 = app->ui.drum.gfx.dx0; *dy0 = app->ui.drum.gfx.dy0;
        *dw = (uint16_t)(app->ui.drum.gfx.dx1 - app->ui.drum.gfx.dx0);
        *dh = (uint16_t)(app->ui.drum.gfx.dy1 - app->ui.drum.gfx.dy0);
        md_gfx_clear_dirty(&app->ui.drum.gfx);
        return true;
    case MS_SLOT_HOP:
        mhp_ui_render(&app->ui.hop, &app->eng.hop);
        if (!app->ui.hop.gfx.dirty) return false;
        *dx0 = app->ui.hop.gfx.dx0; *dy0 = app->ui.hop.gfx.dy0;
        *dw = (uint16_t)(app->ui.hop.gfx.dx1 - app->ui.hop.gfx.dx0);
        *dh = (uint16_t)(app->ui.hop.gfx.dy1 - app->ui.hop.gfx.dy0);
        mhp_gfx_clear_dirty(&app->ui.hop.gfx);
        return true;
    default: return false;
    }
}

bool ms_app_is_screensaver(const ms_app_t *app)
{
    if (!app || app->mode != MS_MODE_APP) return false;
    switch (app->active_slot) {
    case MS_SLOT_ACID: return app->ui.acid.page == MNA_PAGE_SCREENSAVER;
    case MS_SLOT_LOFI: return app->ui.lofi.page == MLF_PAGE_SCREENSAVER;
    case MS_SLOT_DRUM: return app->ui.drum.page == MD_PAGE_SCREENSAVER;
    case MS_SLOT_HOP:  return app->ui.hop.page == MHP_PAGE_SCREENSAVER;
    default: return false;
    }
}
