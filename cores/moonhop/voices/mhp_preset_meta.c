/* MOONHOP v1.3 Preset Metadata — 4 Tracks x 18 Curated Hip-Hop Presets (72 total, 3x repertoire) */
#include "mhp/voices.h"

static const char *k_trk_names[MHP_NUM_TRACKS] = {
    "1:DRUMS", "2:BASS", "3:MID", "4:HI"
};

static const char *k_trk_short[MHP_NUM_TRACKS] = {
    "DRM", "BAS", "MID", "HI"
};

static const char *k_presets[MHP_NUM_TRACKS][MHP_NUM_PRESETS] = {
    {
        "BOOM-BAP 12B", "WESTCOAST 94", "CIRCUIT 808", "LO-FI ROOM",   "JAZZ BRUSH",  "RAGGA DUB",
        "NY 93 DUST",   "COMPTON 92",   "ATL TRAP 808","VINYL BREAK",  "NEO SOUL KT", "KINGSTON DB",
        "GRIMEY MPC",   "G-FUNK SNAP",  "DARK 808",    "DUSTY SP12",   "SMOOTH JAZZ", "STEPPERS DB"
    },
    {
        "WEST MOOG",    "SUB 808 GLD",  "FAT SAW BAS", "PURE SUB",     "REESE PWM",   "DUB ROUND",
        "G-FUNK MOOG",  "LONG 808",     "90S ANLG BS", "DEEP SINE",    "DARK REESE",  "ROOTS SUB",
        "SYNTH FUNK",   "DISTORT 808",  "GRITTY SAW",  "WARM SUB",     "NEURO PWM",   "WEIGHT DUB"
    },
    {
        "BARK TINE EP", "FM E-PIANO",   "WEST BRASS",  "FAT SAW MID",  "DUB ORGAN",   "DUSTY PLUCK",
        "NEO RHODES",   "DX7 BELL EP",  "SYNTH HORNS", "WARM POLY",    "BUBBLE ORG",  "CHOP GUITAR",
        "SOUL WURLI",   "CRYSTAL EP",   "ORCH HIT",    "DARK PAD",     "SKANK CLAV",  "HARP CHOP"
    },
    {
        "WEST WHISTLE", "DREAM PAD HI", "DARK FM BELL","GLASS PLUCK",  "TAPE FLUTE",  "RAGGA STAB",
        "G-FUNK LEAD",  "VELVET AIR",   "TRAP CHIME",  "KALIMBA HI",   "JAZZ FLUTE",  "DUB HORN",
        "HIGH SINE LD", "COSMIC SHIM",  "HAUNT BELL",  "ARPEGGIO PLK", "SOUL WHISTL", "MELODICA"
    }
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
        { 48u, 44u, 72u, 52u }, { 52u, 48u, 78u, 22u }, { 44u, 68u, 66u, 18u },
        { 42u, 52u, 48u, 64u }, { 56u, 58u, 36u, 12u }, { 50u, 50u, 74u, 28u },
        { 44u, 40u, 78u, 68u }, { 48u, 54u, 82u, 30u }, { 38u, 80u, 74u, 26u },
        { 46u, 48u, 58u, 74u }, { 52u, 62u, 42u, 20u }, { 46u, 56u, 78u, 36u },
        { 52u, 36u, 84u, 78u }, { 56u, 44u, 86u, 18u }, { 42u, 76u, 82u, 54u },
        { 40u, 46u, 64u, 82u }, { 60u, 52u, 40u, 16u }, { 54u, 46u, 80u, 32u }
    },
    /* Track 2: Bass [CUTOFF, GLIDE, DRIVE, DECAY] */
    {
        { 46u, 42u, 38u, 62u }, { 58u, 54u, 48u, 82u }, { 52u, 20u, 44u, 56u },
        { 32u, 30u, 14u, 72u }, { 56u, 36u, 52u, 76u }, { 36u, 24u, 20u, 66u },
        { 52u, 58u, 46u, 68u }, { 46u, 64u, 54u, 90u }, { 48u, 26u, 52u, 64u },
        { 26u, 34u, 18u, 80u }, { 48u, 44u, 62u, 82u }, { 30u, 20u, 24u, 74u },
        { 60u, 48u, 42u, 54u }, { 64u, 46u, 74u, 86u }, { 62u, 18u, 66u, 50u },
        { 38u, 28u, 22u, 68u }, { 66u, 40u, 68u, 70u }, { 42u, 22u, 32u, 70u }
    },
    /* Track 3: Mid [CUTOFF, COLOR/FM, ENV/REL, MOD] */
    {
        { 62u, 46u, 58u, 42u }, { 68u, 58u, 62u, 30u }, { 56u, 48u, 50u, 24u },
        { 60u, 54u, 54u, 34u }, { 64u, 44u, 32u, 50u }, { 54u, 40u, 42u, 36u },
        { 56u, 40u, 66u, 54u }, { 74u, 66u, 68u, 38u }, { 64u, 58u, 44u, 20u },
        { 52u, 48u, 72u, 46u }, { 58u, 52u, 26u, 60u }, { 48u, 36u, 38u, 42u },
        { 68u, 52u, 54u, 48u }, { 78u, 72u, 74u, 34u }, { 70u, 64u, 36u, 16u },
        { 46u, 42u, 82u, 52u }, { 72u, 56u, 24u, 56u }, { 62u, 44u, 46u, 30u }
    },
    /* Track 4: Hi [CUTOFF, GLIDE/VIB, DECAY, AIR] */
    {
        { 64u, 62u, 70u, 36u }, { 58u, 32u, 84u, 54u }, { 76u, 18u, 68u, 60u },
        { 72u, 14u, 48u, 52u }, { 62u, 52u, 64u, 48u }, { 74u, 12u, 34u, 56u },
        { 70u, 72u, 76u, 44u }, { 52u, 40u, 90u, 66u }, { 82u, 14u, 74u, 68u },
        { 68u, 10u, 42u, 46u }, { 58u, 60u, 70u, 54u }, { 78u, 20u, 44u, 62u },
        { 74u, 66u, 66u, 32u }, { 64u, 46u, 92u, 76u }, { 80u, 22u, 78u, 64u },
        { 78u,  8u, 36u, 50u }, { 66u, 56u, 68u, 42u }, { 70u, 26u, 52u, 58u }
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
