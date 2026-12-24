/* MOONSUITE FM-1 Main Entry Point (Product ID: FM-1_705) */
#include "ms_hal.h"
#include "ms/ms_app.h"

extern void ms_fm1_bsp_boot_init(void);
extern void ms_fm1_start_irqs(void);
extern void ms_fm1_show_audio_err(void);
extern void ms_fm1_housekeeping(void);
extern void ms_fm1_wait_tick(void);

static ms_app_t g_app;

static void fm1_audio_cb(float *out_lr, uint32_t frames, void *user)
{
    ms_app_audio_process((ms_app_t *)user, out_lr, frames);
}

int main(void)
{
    ms_fm1_bsp_boot_init();

    uint32_t sr = ms_hal_audio_sample_rate();
    ms_app_init(&g_app, ms_hal_display_framebuffer(), sr);

    uint16_t dx0, dy0, dw, dh;
    if (ms_app_render(&g_app, &dx0, &dy0, &dw, &dh)) {
        ms_hal_display_flush_rect(dx0, dy0, dw, dh);
    }

    bool audio_ok = ms_hal_audio_start(fm1_audio_cb, sr, 256u, &g_app);
    ms_fm1_start_irqs();
    if (!audio_ok) {
        ms_fm1_show_audio_err();
        g_app.launcher.needs_redraw = true;
    }

    uint32_t last_us = ms_hal_time_us();
    uint32_t last_led_us = last_us;
    uint32_t last_draw_us = last_us;

    for (;;) {
        ms_fm1_housekeeping();

        if (ms_hal_midi_consume_panic()) {
            ms_app_on_midi_panic(&g_app);
        }
        {
            uint8_t mbuf[32];
            size_t nu = ms_hal_midi_recv(MS_MIDI_USB, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < nu; ++i) ms_app_on_midi_byte(&g_app, mbuf[i]);
            size_t nt = ms_hal_midi_recv(MS_MIDI_TRS, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < nt; ++i) ms_app_on_midi_byte(&g_app, mbuf[i]);
            size_t tx = ms_app_pop_midi_tx(&g_app, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < tx; ++i) (void)ms_hal_midi_send(MS_MIDI_USB, &mbuf[i], 1u);
        }

        uint32_t now_us = ms_hal_time_us();
        uint32_t dt_ms = (now_us - last_us) / 1000u;
        if (dt_ms >= 20u) {
            last_us = now_us;
            ms_app_service(&g_app, dt_ms, now_us);
        }

        ms_input_event_t evt;
        for (unsigned budget = 0u; budget < 24u && ms_hal_input_poll(&evt); ++budget) {
            if (evt.type == MS_EVT_KEY_DOWN)       ms_app_on_key(&g_app, evt.code, true);
            else if (evt.type == MS_EVT_KEY_UP)    ms_app_on_key(&g_app, evt.code, false);
            else if (evt.type == MS_EVT_BTN_DOWN)  ms_app_on_button(&g_app, evt.code, true);
            else if (evt.type == MS_EVT_BTN_UP)    ms_app_on_button(&g_app, evt.code, false);
            else if (evt.type == MS_EVT_ENC_DELTA) ms_app_on_encoder(&g_app, evt.code, evt.value);
        }

        if (now_us - last_led_us >= 50000u) {
            last_led_us = now_us;
            ms_app_update_leds(&g_app);
        }

        uint32_t draw_period = ms_app_is_screensaver(&g_app) ? 125000u : 50000u;
        if (ms_hal_cpu_load_pct() > 75u) draw_period = 125000u;
        if (now_us - last_draw_us < draw_period) {
            ms_fm1_wait_tick();
            continue;
        }
        last_draw_us = now_us;
        if (ms_app_render(&g_app, &dx0, &dy0, &dw, &dh)) {
            ms_hal_display_flush_rect(dx0, dy0, dw, dh);
        }
        ms_fm1_wait_tick();
    }
    return 0;
}
