#ifndef MS_HAL_H
#define MS_HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Audio --- */
typedef void (*ms_audio_cb_t)(float *out_lr, uint32_t frames, void *user);

bool     ms_hal_audio_start(ms_audio_cb_t cb, uint32_t sample_rate,
                            uint32_t block_size, void *user);
void     ms_hal_audio_stop(void);
void     ms_hal_audio_set_muted(bool muted);
uint32_t ms_hal_audio_sample_rate(void);

/* --- Input (keys 0..26, buttons 0..13, encoders 0..6) --- */
typedef enum {
    MS_EVT_NONE = 0,
    MS_EVT_KEY_DOWN,
    MS_EVT_KEY_UP,
    MS_EVT_BTN_DOWN,
    MS_EVT_BTN_UP,
    MS_EVT_ENC_DELTA,
    MS_EVT_POT_MASTER
} ms_input_type_t;

typedef struct {
    ms_input_type_t type;
    uint16_t        code;
    int16_t         value;
    uint32_t        time_us;
} ms_input_event_t;

bool ms_hal_input_poll(ms_input_event_t *out_evt);
void ms_hal_led_set_level(uint16_t led_id, uint8_t level);

/* --- Display (240x240 RGB565) --- */
#define MS_DISP_W 240u
#define MS_DISP_H 240u

uint16_t *ms_hal_display_framebuffer(void);
void      ms_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/* --- MIDI (USB + TRS) --- */
typedef enum {
    MS_MIDI_USB = 0,
    MS_MIDI_TRS = 1
} ms_midi_port_t;

bool   ms_hal_midi_send(ms_midi_port_t port, const uint8_t *data, size_t len);
size_t ms_hal_midi_recv(ms_midi_port_t port, uint8_t *buf, size_t max_len);

/* --- Raw FL_DATA Flash access (absolute flash address 0x097000..0x0E0000) --- */
bool ms_hal_flash_read(uint32_t addr, void *dst, size_t len);
bool ms_hal_flash_erase4k(uint32_t addr);
bool ms_hal_flash_write(uint32_t addr, const void *src, size_t len);

/* --- Timing & CPU telemetry --- */
uint32_t ms_hal_time_us(void);
uint8_t  ms_hal_cpu_load_pct(void);
bool     ms_hal_midi_consume_panic(void);

#ifdef __cplusplus
}
#endif

#endif /* MS_HAL_H */
