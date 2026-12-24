/* MOONLOFI v2.0 Preset Metadata & Curated Warm Lo-Fi Starting Values */
#include "mlf/voices.h"

static const char *k_trk_names[MLF_NUM_TRACKS] = {
    "1:DRUMS", "2:BASS", "3:CHORD", "4:LEAD"
};

static const char *k_trk_short[MLF_NUM_TRACKS] = {
    "DRM", "BAS", "CRD", "TEX"
};

static const char *k_presets[MLF_NUM_TRACKS][MLF_NUM_PRESETS] = {
    { "SP-DUST 12B", "RAINY ROOM",  "VINYL BRUSH", "TAPE CRUNCH", "COZY POCKET", "LO-FI 808"   },
    { "UPRIGHT WRM", "TAPE SUB",    "DUSTY MOOG",  "VELVET SINE", "RHODES LOW",  "VHS BASS"    },
    { "DUSTY TINE",  "CASSETTE EP", "WARM FELT",   "TAPE ORGAN",  "VHS PAD",     "JAZZ GUITAR" },
    { "TAPE FLUTE",  "MUSIC BOX",   "DREAM BELL",  "SOFT WHISTL", "VINYL PLUCK", "CLOUD PAD"   }
};

static const char *k_param_labels[MLF_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "PNCH", "DUST" },
    { "CUTF", "GLID", "WARM", "DCAY" },
    { "CUTF", "WOW ", "ENV ", "TREM" },
    { "CUTF", "VIB ", "DCAY", "AIR " }
};

static const uint8_t k_preset_def[MLF_NUM_TRACKS][MLF_NUM_PRESETS][4] = {
    /* Track 1: Drums [TUNE, DCAY, PNCH, DUST] */
    {
        { 48u, 46u, 64u, 58u }, /* SP-DUST 12B */
        { 44u, 54u, 48u, 66u }, /* RAINY ROOM */
        { 54u, 60u, 36u, 32u }, /* VINYL BRUSH */
        { 46u, 44u, 68u, 62u }, /* TAPE CRUNCH */
        { 50u, 50u, 56u, 44u }, /* COZY POCKET */
        { 44u, 66u, 62u, 38u }  /* LO-FI 808 */
    },
    /* Track 2: Bass [CUTF, GLID, WARM, DCAY] */
    {
        { 44u, 22u, 34u, 52u }, /* UPRIGHT WRM */
        { 34u, 36u, 42u, 74u }, /* TAPE SUB */
        { 48u, 40u, 46u, 62u }, /* DUSTY MOOG */
        { 32u, 28u, 22u, 70u }, /* VELVET SINE */
        { 52u, 18u, 38u, 56u }, /* RHODES LOW */
        { 42u, 44u, 54u, 68u }  /* VHS BASS */
    },
    /* Track 3: Chords / Keys [CUTF, WOW, ENV, TREM] */
    {
        { 56u, 38u, 62u, 46u }, /* DUSTY TINE */
        { 58u, 52u, 64u, 38u }, /* CASSETTE EP */
        { 46u, 32u, 68u, 22u }, /* WARM FELT */
        { 54u, 42u, 48u, 58u }, /* TAPE ORGAN */
        { 50u, 60u, 78u, 34u }, /* VHS PAD */
        { 52u, 28u, 46u, 24u }  /* JAZZ GUITAR */
    },
    /* Track 4: Lead / Texture [CUTF, VIB, DCAY, AIR] */
    {
        { 58u, 54u, 66u, 52u }, /* TAPE FLUTE */
        { 68u, 24u, 56u, 42u }, /* MUSIC BOX */
        { 64u, 34u, 72u, 48u }, /* DREAM BELL */
        { 56u, 60u, 68u, 36u }, /* SOFT WHISTL */
        { 60u, 26u, 48u, 44u }, /* VINYL PLUCK */
        { 52u, 44u, 82u, 66u }  /* CLOUD PAD */
    }
};

const char *mlf_track_name(uint8_t track_id)
{
    return k_trk_names[track_id % MLF_NUM_TRACKS];
}

const char *mlf_track_short(uint8_t track_id)
{
    return k_trk_short[track_id % MLF_NUM_TRACKS];
}

const char *mlf_preset_name(uint8_t track_id, uint8_t preset_idx)
{
    return k_presets[track_id % MLF_NUM_TRACKS][preset_idx % MLF_NUM_PRESETS];
}

const char *mlf_param_label(uint8_t track_id, uint8_t param_idx)
{
    return k_param_labels[track_id % MLF_NUM_TRACKS][param_idx & 3u];
}

void mlf_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MLF_NUM_TRACKS;
    uint8_t pr = preset_idx % MLF_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) {
        out_p[i] = k_preset_def[t][pr][i];
    }
}
