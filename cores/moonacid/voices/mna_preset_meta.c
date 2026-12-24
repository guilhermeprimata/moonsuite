/* MOONACID v2.0 — 4 Acid Tracks x 6 Curated Presets (24 total) Metadata & Defaults */
#include "mna/voices.h"

static const char *k_trk_names[MNA_NUM_TRACKS] = {
    "DRUMS", "ACID A", "ACID B", "RAVE HI"
};

static const char *k_trk_shorts[MNA_NUM_TRACKS] = {
    "DRM", "ACA", "ACB", "RVE"
};

static const char *k_presets[MNA_NUM_TRACKS][MNA_NUM_PRESETS] = {
    /* Track 1: DRUMS (Acid Techno/House 808/909 Kits) */
    { "909 TECHNO",  "808 ELECTRO", "ACID HOUSE",  "RAVE BREAK",  "INDUSTRIAL",  "MINIMAL 909" },
    /* Track 2: ACID A (Primary ZDF Diode-Ladder Acid Bassline) */
    { "CLASSIC SAW", "HOLLOW SQR",  "DEVIL OVRDR", "SQUELCH 24D", "SUB ACID",    "RAVE RESO"   },
    /* Track 3: ACID B (Counter-Acid Line, HPF >=130 Hz, stereo) */
    { "UPPER SAW",   "LIQUID SQR",  "HYPNO 18DB",  "SCREAM DIST", "SYNC LEAD",   "ACID STAB"   },
    /* Track 4: RAVE HI (2-voice Warehouse/Detroit Chords, Stabs, Bells & Arps) */
    { "RAVE STAB",   "DETROIT PAD", "WAREHOUSE",   "LASER BELL",  "CYBER ARP",   "NOISE WASH"  }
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
        { 52u, 48u, 82u, 22u }, /* 909 TECHNO */
        { 46u, 72u, 58u, 14u }, /* 808 ELECTRO */
        { 50u, 55u, 72u, 18u }, /* ACID HOUSE */
        { 56u, 44u, 78u, 46u }, /* RAVE BREAK */
        { 42u, 60u, 90u, 76u }, /* INDUSTRIAL */
        { 58u, 32u, 66u, 10u }  /* MINIMAL 909 */
    },
    /* Track 2: ACID A (CUTF, RESO, EMOD, DCAY) */
    {
        { 38u, 64u, 72u, 42u }, /* CLASSIC SAW */
        { 34u, 68u, 76u, 48u }, /* HOLLOW SQR */
        { 44u, 82u, 84u, 56u }, /* DEVIL OVRDR */
        { 36u, 88u, 80u, 38u }, /* SQUELCH 24D */
        { 26u, 48u, 58u, 52u }, /* SUB ACID */
        { 54u, 78u, 74u, 44u }  /* RAVE RESO */
    },
    /* Track 3: ACID B (CUTF, RESO, EMOD, DCAY) */
    {
        { 52u, 62u, 68u, 36u }, /* UPPER SAW */
        { 48u, 74u, 74u, 42u }, /* LIQUID SQR */
        { 42u, 70u, 64u, 32u }, /* HYPNO 18DB */
        { 58u, 84u, 82u, 48u }, /* SCREAM DIST */
        { 64u, 66u, 72u, 38u }, /* SYNC LEAD */
        { 56u, 76u, 86u, 22u }  /* ACID STAB */
    },
    /* Track 4: RAVE HI (CUTF, GLID, DCAY, AIR) */
    {
        { 68u, 14u, 34u, 52u }, /* RAVE STAB */
        { 56u, 28u, 78u, 62u }, /* DETROIT PAD */
        { 72u, 10u, 42u, 48u }, /* WAREHOUSE */
        { 78u, 18u, 64u, 72u }, /* LASER BELL */
        { 66u, 22u, 30u, 54u }, /* CYBER ARP */
        { 60u, 40u, 84u, 82u }  /* NOISE WASH */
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
