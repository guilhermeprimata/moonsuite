/* MOONLOFI v2.1 Preset Metadata — 4 Tracks x 18 Curated Warm Lo-Fi Presets (72 total, 3x repertoire) */
#include "mlf/voices.h"

static const char *k_trk_names[MLF_NUM_TRACKS] = {
    "1:DRUMS", "2:BASS", "3:CHORD", "4:LEAD"
};

static const char *k_trk_short[MLF_NUM_TRACKS] = {
    "DRM", "BAS", "CRD", "TEX"
};

static const char *k_presets[MLF_NUM_TRACKS][MLF_NUM_PRESETS] = {
    {
        "SP-DUST 12B", "RAINY ROOM",  "VINYL BRUSH", "TAPE CRUNCH", "COZY POCKET", "LO-FI 808",
        "TOKYO LOFI",  "WARM MPC",    "BRUSH JAZZ",  "CASSETTE 90", "MIDNIGHT",    "SUB BOOM 80",
        "CRISP DUST",  "COFFEE SHOP", "SOFT SWING",  "VHS CRACKLE", "BEDROOM KIT", "DUB LO-FI"
    },
    {
        "UPRIGHT WRM", "TAPE SUB",    "DUSTY MOOG",  "VELVET SINE", "RHODES LOW",  "VHS BASS",
        "WOOD BASS",   "DEEP LO-FI",  "ANALOG WARM", "SUB PILLOW",  "WURLY LOW",   "CASSETTE B",
        "JAZZ FINGER", "SMOOTH 808",  "ROUND MOOG",  "SILK SINE",   "ELECTRIC B",  "DUB SUB"
    },
    {
        "DUSTY TINE",  "CASSETTE EP", "WARM FELT",   "TAPE ORGAN",  "VHS PAD",     "JAZZ GUITAR",
        "RHODES 73",   "WURLI 200A",  "SOFT PIANO",  "B3 LOUNGE",   "RAINY PAD",   "HOLLOW GTR",
        "BELL TINES",  "DREAM EP",    "FELT UPRGHT", "CHURCH ORG",  "CLOUD STRG",  "NYLON JAZZ"
    },
    {
        "TAPE FLUTE",  "MUSIC BOX",   "DREAM BELL",  "SOFT WHISTL", "VINYL PLUCK", "CLOUD PAD",
        "BAMBOO FLT",  "CELESTA",     "GLASS CHIME", "G-LOFI SINE", "KALIMBA",     "MIST DRONE",
        "MELLOTRON",   "TOY PIANO",   "CRYSTAL BEL", "WARM LEAD",   "HARP PLUCK",  "STARLIGHT"
    }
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
        { 48u, 46u, 64u, 58u }, { 44u, 54u, 48u, 66u }, { 54u, 60u, 36u, 32u },
        { 46u, 44u, 68u, 62u }, { 50u, 50u, 56u, 44u }, { 44u, 66u, 62u, 38u },
        { 42u, 52u, 58u, 72u }, { 46u, 48u, 70u, 54u }, { 56u, 64u, 32u, 28u },
        { 40u, 56u, 60u, 76u }, { 48u, 62u, 44u, 68u }, { 38u, 76u, 68u, 42u },
        { 54u, 40u, 66u, 48u }, { 50u, 58u, 42u, 52u }, { 58u, 54u, 40u, 24u },
        { 44u, 46u, 72u, 80u }, { 52u, 44u, 52u, 40u }, { 46u, 60u, 64u, 46u }
    },
    /* Track 2: Bass [CUTF, GLID, WARM, DCAY] */
    {
        { 44u, 22u, 34u, 52u }, { 34u, 36u, 42u, 74u }, { 48u, 40u, 46u, 62u },
        { 32u, 28u, 22u, 70u }, { 52u, 18u, 38u, 56u }, { 42u, 44u, 54u, 68u },
        { 38u, 16u, 44u, 60u }, { 28u, 42u, 52u, 82u }, { 44u, 34u, 60u, 66u },
        { 26u, 36u, 28u, 78u }, { 48u, 20u, 46u, 50u }, { 36u, 48u, 64u, 72u },
        { 54u, 14u, 30u, 46u }, { 36u, 50u, 40u, 80u }, { 56u, 32u, 42u, 58u },
        { 34u, 24u, 18u, 68u }, { 58u, 16u, 34u, 52u }, { 30u, 28u, 48u, 76u }
    },
    /* Track 3: Chords / Keys [CUTF, WOW, ENV, TREM] */
    {
        { 56u, 38u, 62u, 46u }, { 58u, 52u, 64u, 38u }, { 46u, 32u, 68u, 22u },
        { 54u, 42u, 48u, 58u }, { 50u, 60u, 78u, 34u }, { 52u, 28u, 46u, 24u },
        { 52u, 30u, 58u, 54u }, { 62u, 44u, 56u, 62u }, { 40u, 48u, 74u, 18u },
        { 48u, 36u, 52u, 68u }, { 44u, 68u, 84u, 42u }, { 46u, 22u, 50u, 30u },
        { 68u, 34u, 64u, 48u }, { 64u, 58u, 70u, 44u }, { 50u, 26u, 62u, 16u },
        { 58u, 46u, 44u, 52u }, { 56u, 64u, 86u, 38u }, { 60u, 20u, 42u, 20u }
    },
    /* Track 4: Lead / Texture [CUTF, VIB, DCAY, AIR] */
    {
        { 58u, 54u, 66u, 52u }, { 68u, 24u, 56u, 42u }, { 64u, 34u, 72u, 48u },
        { 56u, 60u, 68u, 36u }, { 60u, 26u, 48u, 44u }, { 52u, 44u, 82u, 66u },
        { 52u, 64u, 74u, 58u }, { 74u, 20u, 62u, 48u }, { 70u, 28u, 78u, 56u },
        { 50u, 70u, 72u, 30u }, { 64u, 18u, 42u, 38u }, { 46u, 52u, 88u, 74u },
        { 62u, 48u, 70u, 62u }, { 78u, 16u, 50u, 40u }, { 76u, 30u, 80u, 64u },
        { 60u, 56u, 64u, 42u }, { 66u, 22u, 54u, 50u }, { 58u, 40u, 90u, 78u }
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
