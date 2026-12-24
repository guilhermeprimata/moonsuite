#ifndef MS_APP_H
#define MS_APP_H

#include "mna/engine.h"
#include "mna/ui.h"
#include "mna/storage.h"

#include "mlf/engine.h"
#include "mlf/ui.h"
#include "mlf/storage.h"

#include "md/engine.h"
#include "md/ui.h"
#include "md/storage.h"

#include "mhp/engine.h"
#include "mhp/ui.h"
#include "mhp/storage.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MS_PRODUCT_ID "FM-1_705"

/* FL_DATA Partition Table (0x097000 .. 0x0E0000 = 292 KiB) */
#define MS_FL_ACID_BASE  0x097000u
#define MS_FL_ACID_SLOT  (52u * 1024u) /* 2 x 52 KiB = 104 KiB */
#define MS_FL_LOFI_BASE  0x0B1000u
#define MS_FL_LOFI_SLOT  (36u * 1024u) /* 2 x 36 KiB =  72 KiB */
#define MS_FL_DRUM_BASE  0x0C3000u
#define MS_FL_DRUM_SLOT  (40u * 1024u) /* 2 x 40 KiB =  80 KiB */
#define MS_FL_HOP_BASE   0x0D7000u
#define MS_FL_HOP_SLOT   (16u * 1024u) /* 2 x 16 KiB =  32 KiB */
#define MS_FL_META_BASE  0x0DF000u
#define MS_FL_META_SIZE  (4u * 1024u)  /* 1 x  4 KiB =   4 KiB */

#define MS_META_MAGIC    0x4955534Du   /* 'MSUI' */
#define MS_META_VERSION  1u

typedef enum {
    MS_SLOT_ACID = 0,
    MS_SLOT_LOFI = 1,
    MS_SLOT_DRUM = 2,
    MS_SLOT_HOP  = 3,
    MS_SLOT_COUNT = 4
} ms_slot_id_t;

typedef enum {
    MS_MODE_LAUNCHER = 0,
    MS_MODE_APP      = 1
} ms_mode_t;

/* Overlapped SRAM unions: only ONE engine + UI active at any time */
typedef union {
    mna_engine_t acid;
    mlf_engine_t lofi;
    md_engine_t  drum;
    mhp_engine_t hop;
} ms_engine_union_t;

typedef union {
    mna_ui_t acid;
    mlf_ui_t lofi;
    md_ui_t  drum;
    mhp_ui_t hop;
} ms_ui_union_t;

/* Persistent MoonSuite metadata in 0x0DF000..0x0E0000 */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t  last_instrument;  /* 0..3 */
    uint8_t  boot_to_launcher; /* 1 = show 2x2 Launcher on boot */
    uint32_t seq_gen;
    uint32_t crc32;
} ms_meta_t;

typedef struct {
    bool     active;
    uint8_t  selected;         /* 0..3 */
    uint32_t anim_ms;
    uint16_t anim_frame;
    bool     needs_redraw;
    bool     dirty;
    uint16_t *fb;
} ms_launcher_t;

typedef struct {
    ms_engine_union_t eng;
    ms_ui_union_t     ui;
    ms_launcher_t     launcher;

    ms_mode_t         mode;
    ms_slot_id_t      active_slot;
    uint32_t          sample_rate;

    /* Active instrument dirty tracking */
    uint32_t          saved_gen;
    uint32_t          last_edit_us;

    /* Global HOME (8) + GLO (7) return-to-launcher combo */
    bool              btn_home_down;
    bool              btn_glo_down;
    uint32_t          combo_hold_ms;
    bool              combo_fired;

    /* Meta persistence */
    ms_meta_t         meta;
    bool              meta_valid;

    uint16_t         *fb;
} ms_app_t;

/* Core MoonSuite lifecycle */
void ms_app_init(ms_app_t *app, uint16_t *fb, uint32_t sample_rate);
void ms_app_audio_process(ms_app_t *app, float *out_lr, uint32_t frames);
void ms_app_service(ms_app_t *app, uint32_t dt_ms, uint32_t now_us);
void ms_app_on_button(ms_app_t *app, uint16_t btn_id, bool pressed);
void ms_app_on_key(ms_app_t *app, uint16_t key_id, bool pressed);
void ms_app_on_encoder(ms_app_t *app, uint16_t enc_id, int16_t delta);
void ms_app_on_midi_byte(ms_app_t *app, uint8_t byte);
void ms_app_on_midi_panic(ms_app_t *app);
size_t ms_app_pop_midi_tx(ms_app_t *app, uint8_t *buf, size_t cap);
void ms_app_update_leds(const ms_app_t *app);
bool ms_app_render(ms_app_t *app, uint16_t *dx0, uint16_t *dy0, uint16_t *dw, uint16_t *dh);
bool ms_app_is_screensaver(const ms_app_t *app);

/* Hot-swap & Launcher control */
void ms_app_enter_launcher(ms_app_t *app);
void ms_app_launch_slot(ms_app_t *app, ms_slot_id_t slot);
bool ms_app_save_active(ms_app_t *app);
bool ms_app_meta_load(ms_meta_t *out_meta);
bool ms_app_meta_save(const ms_meta_t *meta);

/* Launcher 2x2 UI (implemented in ms_launcher.c) */
void ms_launcher_init(ms_launcher_t *l, uint16_t *fb, uint8_t initial_sel);
void ms_launcher_service(ms_launcher_t *l, uint32_t dt_ms);
void ms_launcher_render(ms_launcher_t *l, const ms_meta_t *meta);

#ifdef __cplusplus
}
#endif

#endif /* MS_APP_H */
