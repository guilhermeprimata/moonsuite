/* MOONHOP Preset Metadata & Curated Starting Values (100% trademark-free original labels) */
#include "mhp/voices.h"

static const char *k_trk_names[MHP_NUM_TRACKS] = {
    "1:DRUMS", "2:BASS", "3:MID", "4:HI"
};

static const char *k_trk_short[MHP_NUM_TRACKS] = {
    "DRM", "BAS", "MID", "HI"
};

static const char *k_presets[MHP_NUM_TRACKS][MHP_NUM_PRESETS] = {
    { "BOOM-BAP 12B", "WESTCOAST 94", "CIRCUIT 808", "LO-FI ROOM",   "JAZZ BRUSH",  "RAGGA DUB"   },
    { "WEST MOOG",    "SUB 808 GLD",  "FAT SAW BAS", "PURE SUB",     "REESE PWM",   "DUB ROUND"   },
    { "BARK TINE EP", "FM E-PIANO",   "WEST BRASS",  "FAT SAW MID",  "DUB ORGAN",   "DUSTY PLUCK" },
    { "WEST WHISTLE", "DREAM PAD HI", "DARK FM BELL","GLASS PLUCK",  "TAPE FLUTE",  "RAGGA STAB"  }
};

static const char *k_param_labels[MHP_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "PNCH", "GRIT" },
    { "CUTF", "GLID", "DRIV", "DCAY" },
    { "CUTF", "COLR", "ENV ", "MOD " },
    { "CUTF", "GLID", "DCAY", "AIR " }
};

static const uint8_t k_preset_def[MHP_NUM_TRACKS][MHP_NUM_PRESETS][4] = {
    /* Track 1: Drums [TUNE, DECAY, PUNCH, GRIT] */
    {
        { 48u, 44u, 72u, 52u }, /* BOOM-BAP 12B */
        { 52u, 48u, 78u, 22u }, /* WESTCOAST 94 */
        { 44u, 68u, 66u, 18u }, /* CIRCUIT 808 */
        { 42u, 52u, 48u, 64u }, /* LO-FI ROOM */
        { 56u, 58u, 36u, 12u }, /* JAZZ BRUSH */
        { 50u, 50u, 74u, 28u }  /* RAGGA DUB */
    },
    /* Track 2: Bass [CUTOFF, GLIDE, DRIVE, DECAY] */
    {
        { 46u, 42u, 38u, 62u }, /* WEST MOOG */
        { 58u, 54u, 48u, 82u }, /* SUB 808 GLD */
        { 52u, 20u, 44u, 56u }, /* FAT SAW BAS */
        { 32u, 30u, 14u, 72u }, /* PURE SUB */
        { 56u, 36u, 52u, 76u }, /* REESE PWM */
        { 36u, 24u, 20u, 66u }  /* DUB ROUND */
    },
    /* Track 3: Mid [CUTOFF, COLOR/FM, ENV/REL, MOD] */
    {
        { 62u, 46u, 58u, 42u }, /* BARK TINE EP */
        { 68u, 58u, 62u, 30u }, /* FM E-PIANO */
        { 56u, 48u, 50u, 24u }, /* WEST BRASS */
        { 60u, 54u, 54u, 34u }, /* FAT SAW MID */
        { 64u, 44u, 32u, 50u }, /* DUB ORGAN */
        { 54u, 40u, 42u, 36u }  /* DUSTY PLUCK */
    },
    /* Track 4: Hi [CUTOFF, GLIDE/VIB, DECAY, AIR] */
    {
        { 64u, 62u, 70u, 36u }, /* WEST WHISTLE */
        { 58u, 32u, 84u, 54u }, /* DREAM PAD HI */
        { 76u, 18u, 68u, 60u }, /* DARK FM BELL */
        { 72u, 14u, 48u, 52u }, /* GLASS PLUCK */
        { 62u, 52u, 64u, 48u }, /* TAPE FLUTE */
        { 74u, 12u, 34u, 56u }  /* RAGGA STAB */
    }
};

const char *mhp_track_name(uint8_t track_id)
{
    return k_trk_names[track_id % MHP_NUM_TRACKS];
}

const char *mhp_track_short(uint8_t track_id)
{
    return k_trk_short[track_id % MHP_NUM_TRACKS];
}

const char *mhp_preset_name(uint8_t track_id, uint8_t preset_idx)
{
    return k_presets[track_id % MHP_NUM_TRACKS][preset_idx % MHP_NUM_PRESETS];
}

const char *mhp_param_label(uint8_t track_id, uint8_t param_idx)
{
    return k_param_labels[track_id % MHP_NUM_TRACKS][param_idx & 3u];
}

void mhp_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MHP_NUM_TRACKS;
    uint8_t pr = preset_idx % MHP_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) {
        out_p[i] = k_preset_def[t][pr][i];
    }
}
