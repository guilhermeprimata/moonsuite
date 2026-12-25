#undef NDEBUG
#include "ms/ms_app.h"
#include "ms_hal.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Simulated 292 KiB FL_DATA [0x097000 .. 0x0E0000) */
#define SIM_FL_BASE 0x097000u
#define SIM_FL_SIZE (0x0E0000u - 0x097000u)

static uint8_t  g_sim_flash[SIM_FL_SIZE];
static uint16_t g_sim_fb[MS_DISP_W * MS_DISP_H];
static bool     g_sim_muted = false;
static uint32_t g_sim_us = 1000000u;

bool ms_hal_audio_start(ms_audio_cb_t cb, uint32_t sr, uint32_t bs, void *u) { (void)cb; (void)sr; (void)bs; (void)u; return true; }
void ms_hal_audio_stop(void) {}
void ms_hal_audio_set_muted(bool muted) { g_sim_muted = muted; }
uint32_t ms_hal_audio_sample_rate(void) { return 44118u; }
bool ms_hal_input_poll(ms_input_event_t *out_evt) { (void)out_evt; return false; }
void ms_hal_led_set_level(uint16_t led_id, uint8_t level) { (void)led_id; (void)level; }
uint16_t *ms_hal_display_framebuffer(void) { return g_sim_fb; }
void ms_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h) { (void)x; (void)y; (void)w; (void)h; }
bool ms_hal_midi_send(ms_midi_port_t port, const uint8_t *data, size_t len) { (void)port; (void)data; (void)len; return true; }
size_t ms_hal_midi_recv(ms_midi_port_t port, uint8_t *buf, size_t max_len) { (void)port; (void)buf; (void)max_len; return 0u; }
uint32_t ms_hal_time_us(void) { return g_sim_us; }
uint8_t ms_hal_cpu_load_pct(void) { return 15u; }
bool ms_hal_midi_consume_panic(void) { return false; }

bool ms_hal_flash_read(uint32_t addr, void *dst, size_t len)
{
    if (addr < SIM_FL_BASE || addr + len > SIM_FL_BASE + SIM_FL_SIZE) return false;
    memcpy(dst, &g_sim_flash[addr - SIM_FL_BASE], len);
    return true;
}

bool ms_hal_flash_erase4k(uint32_t addr)
{
    if ((addr & 0xFFFu) || addr < SIM_FL_BASE || addr + 4096u > SIM_FL_BASE + SIM_FL_SIZE) return false;
    memset(&g_sim_flash[addr - SIM_FL_BASE], 0xFF, 4096u);
    return true;
}

bool ms_hal_flash_write(uint32_t addr, const void *src, size_t len)
{
    if (addr < SIM_FL_BASE || addr + len > SIM_FL_BASE + SIM_FL_SIZE) return false;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0u; i < len; ++i) {
        g_sim_flash[addr - SIM_FL_BASE + i] &= s[i];
    }
    return true;
}

/* Direct standalone partition reader for cross-firmware verification */
static uint32_t g_test_base = 0u;
static uint32_t g_test_slot_sz = 0u;
static bool direct_read(uint32_t slot, uint32_t off, void *dst, size_t len)
{
    if (slot >= 2u || off + len > g_test_slot_sz) return false;
    return ms_hal_flash_read(g_test_base + slot * g_test_slot_sz + off, dst, len);
}
static bool direct_erase(uint32_t slot) { (void)slot; return false; }
static bool direct_write(uint32_t slot, uint32_t off, const void *src, size_t len) { (void)slot; (void)off; (void)src; (void)len; return false; }

static ms_app_t g_app;

int main(void)
{
    memset(g_sim_flash, 0xFF, sizeof(g_sim_flash));
    printf("sizeof(ms_engine_union_t) = %zu B\n", sizeof(ms_engine_union_t));
    printf("sizeof(ms_ui_union_t)     = %zu B\n", sizeof(ms_ui_union_t));
    assert(sizeof(ms_engine_union_t) <= 165000u);
    assert(sizeof(ms_ui_union_t) <= 256u);

    ms_app_init(&g_app, g_sim_fb, 44118u);
    assert(g_app.mode == MS_MODE_LAUNCHER);

    uint16_t dx0, dy0, dw, dh;
    assert(ms_app_render(&g_app, &dx0, &dy0, &dw, &dh));
    assert(dw == 240u && dh == 240u);

    float audio[512];
    for (int s = 0; s < MS_SLOT_COUNT; ++s) {
        ms_app_launch_slot(&g_app, (ms_slot_id_t)s);
        assert(g_app.mode == MS_MODE_APP);
        assert(g_app.active_slot == (ms_slot_id_t)s);
        assert(!g_sim_muted);

        /* Modify & save each instrument */
        if (s == MS_SLOT_ACID) g_app.eng.acid.project.bpm = 142u;
        if (s == MS_SLOT_LOFI) g_app.eng.lofi.project.bpm = 78u;
        if (s == MS_SLOT_DRUM) g_app.eng.drum.project.bpm = 128u;
        if (s == MS_SLOT_HOP)  g_app.eng.hop.project.bpm  = 95u;
        assert(ms_app_save_active(&g_app));

        /* Render & process audio */
        ms_app_service(&g_app, 20u, g_sim_us);
        (void)ms_app_render(&g_app, &dx0, &dy0, &dw, &dh);
        ms_app_audio_process(&g_app, audio, 256u);
        for (int i = 0; i < 512; ++i) {
            assert(isfinite(audio[i]));
        }

        /* Test HOME (8) + GLO (7) 500ms return combo */
        ms_app_on_button(&g_app, 8u, true);
        ms_app_on_button(&g_app, 7u, true);
        ms_app_service(&g_app, 250u, g_sim_us + 250000u);
        assert(g_app.mode == MS_MODE_APP);
        ms_app_service(&g_app, 260u, g_sim_us + 510000u);
        assert(g_app.mode == MS_MODE_LAUNCHER);
    }

    /* Verify meta sector */
    ms_meta_t meta;
    assert(ms_app_meta_load(&meta));
    assert(meta.magic == MS_META_MAGIC);
    assert(meta.last_instrument == MS_SLOT_HOP);

    /* Verify cross-firmware Flash compatibility in each standalone partition */
    g_test_base = MS_FL_ACID_BASE; g_test_slot_sz = MS_FL_ACID_SLOT;
    mna_project_t p_acid; mna_project_init_default(&p_acid);
    mna_storage_io_t io_a = { direct_read, direct_erase, direct_write, 2u };
    assert(mna_storage_load(&io_a, &p_acid, NULL) && p_acid.bpm == 142u);

    g_test_base = MS_FL_LOFI_BASE; g_test_slot_sz = MS_FL_LOFI_SLOT;
    mlf_project_t p_lofi; mlf_project_init_default(&p_lofi);
    mlf_storage_io_t io_l = { direct_read, direct_erase, direct_write, 2u };
    assert(mlf_storage_load(&io_l, &p_lofi, NULL) && p_lofi.bpm == 78u);

    g_test_base = MS_FL_DRUM_BASE; g_test_slot_sz = MS_FL_DRUM_SLOT;
    md_project_t p_drum; md_project_init_defaults(&p_drum);
    md_storage_io_t io_d = { direct_read, direct_erase, direct_write, 2u };
    assert(md_storage_load(&io_d, &p_drum, NULL) && p_drum.bpm == 128u);

    g_test_base = MS_FL_HOP_BASE; g_test_slot_sz = MS_FL_HOP_SLOT;
    mhp_project_t p_hop; mhp_project_init_default(&p_hop);
    mhp_storage_io_t io_h = { direct_read, direct_erase, direct_write, 2u };
    assert(mhp_storage_load(&io_h, &p_hop, NULL) && p_hop.bpm == 95u);

    /* Verify MoonDrum end-to-end normalized button mapping (0..13) inside MOONSUITE */
    ms_app_launch_slot(&g_app, MS_SLOT_DRUM);
    assert(g_app.ui.drum.page == MD_PAGE_STYLE);
    /* HOME (8) tap cycles STYLE -> MAIN -> VOICE -> STYLE */
    ms_app_on_button(&g_app, 8u, true); ms_app_on_button(&g_app, 8u, false);
    assert(g_app.ui.drum.page == MD_PAGE_MAIN);
    ms_app_on_button(&g_app, 8u, true); ms_app_on_button(&g_app, 8u, false);
    assert(g_app.ui.drum.page == MD_PAGE_VOICE);
    ms_app_on_button(&g_app, 8u, true); ms_app_on_button(&g_app, 8u, false);
    assert(g_app.ui.drum.page == MD_PAGE_STYLE);
    /* HOME (8) hold 600ms opens MIXER */
    ms_app_on_button(&g_app, 8u, true);
    ms_app_service(&g_app, 600u, g_sim_us + 600000u);
    ms_app_on_button(&g_app, 8u, false);
    assert(g_app.ui.drum.page == MD_PAGE_MIXER);
    /* SEL(3)=Kick, ENV(4)=Clap, LFO(5)=Ride, EDIT(6)=Hats pattern buttons */
    ms_app_on_button(&g_app, 3u, true); ms_app_on_button(&g_app, 3u, false);
    assert(g_app.ui.drum.selected_track == MD_TRK_BD);
    ms_app_on_button(&g_app, 4u, true); ms_app_on_button(&g_app, 4u, false);
    assert(g_app.ui.drum.selected_track == MD_TRK_CP);
    ms_app_on_button(&g_app, 5u, true); ms_app_on_button(&g_app, 5u, false);
    assert(g_app.ui.drum.selected_track == MD_TRK_CY);
    ms_app_on_button(&g_app, 6u, true); ms_app_on_button(&g_app, 6u, false);
    assert(g_app.ui.drum.selected_track == MD_TRK_CH);
    /* SAVE(9)=Kick, ARP(10)=Clap, SEQ(11)=Ride, PLAY(12)=Hats quick-tap mute toggle */
    const uint16_t mbtns[4] = { 9u, 10u, 11u, 12u };
    const uint8_t  mtrks[4] = { MD_TRK_BD, MD_TRK_CP, MD_TRK_CY, MD_TRK_CH };
    for (int i = 0; i < 4; ++i) {
        ms_app_on_button(&g_app, mbtns[i], true); ms_app_on_button(&g_app, mbtns[i], false);
        assert((g_app.eng.drum.project.mute_mask & (1u << mtrks[i])) != 0u);
        ms_app_on_button(&g_app, mbtns[i], true); ms_app_on_button(&g_app, mbtns[i], false);
        assert((g_app.eng.drum.project.mute_mask & (1u << mtrks[i])) == 0u);
    }
    /* OCT+ (1) toggles Play/Stop */
    ms_app_on_button(&g_app, 1u, true); ms_app_on_button(&g_app, 1u, false);
    ms_app_audio_process(&g_app, audio, 64u);
    assert(g_app.eng.drum.seq.running);

    printf("ALL MOONSUITE HOST TESTS PASSED!\n");
    return 0;
}
