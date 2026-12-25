/* MOONACID v2.1 — 4 Acid Tracks x 18 Curated Presets (72 total, 3x repertoire) Metadata & Defaults */
#include "mna/voices.h"

static const char *k_trk_names[MNA_NUM_TRACKS] = {
    "DRUMS", "ACID A", "ACID B", "RAVE HI"
};

static const char *k_trk_shorts[MNA_NUM_TRACKS] = {
    "DRM", "ACA", "ACB", "RVE"
};

static const char *k_presets[MNA_NUM_TRACKS][MNA_NUM_PRESETS] = {
    /* Track 1: DRUMS (18 Acid/Techno/House/Rave/Electro Kits across 3 character banks) */
    {
        "909 TECHNO",  "808 ELECTRO", "ACID HOUSE",  "RAVE BREAK",  "INDUSTRIAL",  "MINIMAL 909",
        "BERLIN 909",  "MIAMI 808",   "CHICAGO 707", "JUNGLE BRK",  "WAREHSE DRK", "DUB TECHNO",
        "HARD 909",    "DETROIT 808", "JACKIN HSE",  "ACID TRANCE", "GABBER KCK",  "MICRO CLICK"
    },
    /* Track 2: ACID A (18 ZDF Diode-Ladder Acid Basslines) */
    {
        "CLASSIC SAW", "HOLLOW SQR",  "DEVIL OVRDR", "SQUELCH 24D", "SUB ACID",    "RAVE RESO",
        "WARM 303",    "RUBBER SQR",  "TUBE ACID",   "LIQUID 303",  "DEEP 808SUB", "CHICAGO SAW",
        "SCREAM 303",  "ACID PULSE",  "DISTORT 303", "LASER SQLCH", "DARK TECH",   "SHARP RAVE"
    },
    /* Track 3: ACID B (18 Counter-Acid Lines, HPF >=130 Hz, stereo) */
    {
        "UPPER SAW",   "LIQUID SQR",  "HYPNO 18DB",  "SCREAM DIST", "SYNC LEAD",   "ACID STAB",
        "DETROIT B",   "BUBBLE SQR",  "TAPE COUNTER","FUZZY ACID",  "FM SYNC B",   "PLUCK ACID",
        "TRANCE SAW",  "GLASS SQR",   "BERLIN RESO", "RAZOR ACID",  "HIGH SYNC",   "CHORD ACID"
    },
    /* Track 4: RAVE HI (18 Warehouse/Detroit Chords, Stabs, Bells & Arps) */
    {
        "RAVE STAB",   "DETROIT PAD", "WAREHOUSE",   "LASER BELL",  "CYBER ARP",   "NOISE WASH",
        "HOOVER STB",  "WARM STRING", "CHORD HIT",   "FM CHIME",    "TRANCE ARP",  "AIR SWEEP",
        "ORGAN STAB",  "COSMIC PAD",  "92 PIANO",    "ACID BELL",   "SEQ PLUCK",   "DUB SHIMMR"
    }
};

static const char *k_param_labels[MNA_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "PNCH", "GRIT" }, /* DRUMS */
    { "CUTF", "RESO", "EMOD", "DCAY" }, /* ACID A */
    { "CUTF", "RESO", "EMOD", "DCAY" }, /* ACID B */
    { "CUTF", "GLID", "DCAY", "AIR"  }  /* RAVE HI */
};

static const uint8_t k_preset_defaults[MNA_NUM_TRACKS][MNA_NUM_PRESETS][4] = {
    /* Track 1: DRUMS (TUNE, DCAY, PNCH, GRIT) */
    {
        { 52u, 48u, 82u, 22u }, { 46u, 72u, 58u, 14u }, { 50u, 55u, 72u, 18u },
        { 56u, 44u, 78u, 46u }, { 42u, 60u, 90u, 76u }, { 58u, 32u, 66u, 10u },
        { 46u, 58u, 88u, 38u }, { 38u, 88u, 64u, 26u }, { 54u, 46u, 68u, 30u },
        { 62u, 38u, 84u, 54u }, { 36u, 70u, 92u, 82u }, { 48u, 42u, 58u, 24u },
        { 56u, 52u, 94u, 64u }, { 44u, 64u, 70u, 20u }, { 52u, 50u, 76u, 28u },
        { 58u, 40u, 86u, 32u }, { 40u, 66u, 96u, 92u }, { 64u, 24u, 72u, 12u }
    },
    /* Track 2: ACID A (CUTF, RESO, EMOD, DCAY) */
    {
        { 38u, 64u, 72u, 42u }, { 34u, 68u, 76u, 48u }, { 44u, 82u, 84u, 56u },
        { 36u, 88u, 80u, 38u }, { 26u, 48u, 58u, 52u }, { 54u, 78u, 74u, 44u },
        { 30u, 56u, 64u, 58u }, { 28u, 74u, 72u, 62u }, { 40u, 70u, 78u, 50u },
        { 46u, 84u, 86u, 46u }, { 22u, 40u, 48u, 68u }, { 42u, 66u, 68u, 40u },
        { 58u, 92u, 90u, 36u }, { 48u, 76u, 82u, 32u }, { 52u, 88u, 88u, 60u },
        { 62u, 90u, 84u, 28u }, { 32u, 62u, 66u, 54u }, { 66u, 80u, 78u, 34u }
    },
    /* Track 3: ACID B (CUTF, RESO, EMOD, DCAY) */
    {
        { 52u, 62u, 68u, 36u }, { 48u, 74u, 74u, 42u }, { 42u, 70u, 64u, 32u },
        { 58u, 84u, 82u, 48u }, { 64u, 66u, 72u, 38u }, { 56u, 76u, 86u, 22u },
        { 46u, 58u, 60u, 50u }, { 40u, 80u, 78u, 44u }, { 38u, 64u, 58u, 46u },
        { 54u, 78u, 76u, 54u }, { 68u, 72u, 80u, 30u }, { 60u, 68u, 84u, 18u },
        { 72u, 74u, 76u, 40u }, { 66u, 82u, 70u, 36u }, { 50u, 86u, 82u, 34u },
        { 74u, 90u, 88u, 44u }, { 78u, 68u, 74u, 28u }, { 62u, 60u, 78u, 26u }
    },
    /* Track 4: RAVE HI (CUTF, GLID, DCAY, AIR) */
    {
        { 68u, 14u, 34u, 52u }, { 56u, 28u, 78u, 62u }, { 72u, 10u, 42u, 48u },
        { 78u, 18u, 64u, 72u }, { 66u, 22u, 30u, 54u }, { 60u, 40u, 84u, 82u },
        { 62u, 46u, 48u, 44u }, { 48u, 36u, 88u, 58u }, { 74u,  8u, 36u, 42u },
        { 82u, 12u, 70u, 76u }, { 70u, 16u, 26u, 60u }, { 52u, 54u, 90u, 88u },
        { 64u,  6u, 40u, 38u }, { 58u, 42u, 92u, 78u }, { 76u,  4u, 52u, 46u },
        { 84u, 24u, 58u, 68u }, { 72u, 10u, 22u, 50u }, { 66u, 32u, 82u, 84u }
    }
};

const char *mna_track_name(uint8_t track_id)
{
    return k_trk_names[track_id % MNA_NUM_TRACKS];
}

const char *mna_track_short(uint8_t track_id)
{
    return k_trk_shorts[track_id % MNA_NUM_TRACKS];
}

const char *mna_preset_name(uint8_t track_id, uint8_t preset_id)
{
    return k_presets[track_id % MNA_NUM_TRACKS][preset_id % MNA_NUM_PRESETS];
}

const char *mna_param_label(uint8_t track_id, uint8_t param_idx)
{
    return k_param_labels[track_id % MNA_NUM_TRACKS][param_idx & 3u];
}

void mna_preset_defaults(uint8_t track_id, uint8_t preset_id, uint8_t out_p[4])
{
    if (!out_p) return;
    uint8_t t = track_id % MNA_NUM_TRACKS;
    uint8_t p = preset_id % MNA_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) {
        out_p[i] = k_preset_defaults[t][p][i];
    }
}
