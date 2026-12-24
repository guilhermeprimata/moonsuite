#ifndef MD_TYPES_H
#define MD_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MD_VERSION_STRING    "1.0.0"
#define MD_ABOUT_AUTHOR      "PROJETO PRIMATA AUDIOTECH"
#define MD_ABOUT_TAGLINE     "HYBRID RHYTHM MACHINE"
#define MD_ABOUT_PROJECT_URL "https://audiotech.projetoprimata.com/moondrum/"

/* Native exact FM-1 I2S rate = 24,000,000 / 544 = 44,117.6470588 Hz */
#define MD_NATIVE_RATE_NUM   24000000u
#define MD_NATIVE_RATE_DIV   544u
#define MD_DEFAULT_RATE      44118u
#define MD_RATE_INV          (544.0f / 24000000.0f)

typedef enum {
    MD_TRK_BD = 0, /* Bass Drum */
    MD_TRK_SD,     /* Snare Drum */
    MD_TRK_LT,     /* Low Tom / Low Conga (alt) */
    MD_TRK_MT,     /* Mid Tom / Mid Conga (alt) */
    MD_TRK_HT,     /* High Tom / High Conga (alt) */
    MD_TRK_RS,     /* Rimshot / Claves (alt) */
    MD_TRK_CP,     /* Hand Clap / Maracas (alt) */
    MD_TRK_CH,     /* Closed Hi-Hat */
    MD_TRK_OH,     /* Open Hi-Hat (chokes mutually with CH) */
    MD_TRK_CY,     /* Cymbal / Ride (alt) */
    MD_TRK_CB,     /* Cowbell / Metallic Perc */
    MD_NUM_TRACKS
} md_track_id_t;

typedef enum {
    MD_CHAR_808 = 0,
    MD_CHAR_909 = 1,
    MD_CHAR_HYBRID = 2,
    MD_CHAR_COUNT
} md_voice_char_t;

typedef enum {
    MD_PART_A = 0,
    MD_PART_B = 1,
    MD_PART_AB = 2
} md_part_mode_t;

typedef enum {
    MD_SCALE_1_16 = 0,
    MD_SCALE_1_8T = 1,
    MD_SCALE_1_16T = 2,
    MD_SCALE_1_32 = 3,
    MD_SCALE_COUNT
} md_scale_mode_t;

static inline float md_clampf(float x, float lo, float hi)
{
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static inline float md_fabsf(float x)
{
    return (x < 0.0f) ? -x : x;
}

static inline float md_fmaxf(float a, float b)
{
    return (a > b) ? a : b;
}

static inline float md_flush_denormal(float x)
{
    return (x > -1e-18f && x < 1e-18f) ? 0.0f : x;
}

#ifdef __cplusplus
}
#endif

#endif /* MD_TYPES_H */
