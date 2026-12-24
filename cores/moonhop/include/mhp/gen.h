#ifndef MHP_GEN_H
#define MHP_GEN_H

#include "mhp/types.h"

/* Analyze current playing/recorded notes across Bass, Mid, Hi -> infer key, scale & bar chords */
void mhp_analyze_harmony(const mhp_project_t *proj, mhp_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Hip-Hop composition governed by CAOS (0..100) */
void mhp_gen_full_beat(mhp_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes) of one track, preserving timbre and locking to live harmony */
void mhp_gen_vary_track_pattern(mhp_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre parameters of one track (keep preset + pattern) scaled by CAOS */
void mhp_gen_mutate_track_params(mhp_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable parameters scaled by CAOS (keep pattern) */
void mhp_gen_new_track_preset(mhp_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mhp_gen_clear_track(mhp_project_t *proj, uint8_t track_id);

/* Auto-Mix DJ arranger (called at bar boundaries when GLO Auto Mode is ON; starts from existing beat!) */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=GRV, 1=BLD, 2=DRP, 3=HOK, 4=SWP, 5=DUB, 6=VAR */
    uint8_t  saved_mutes[MHP_NUM_TRACKS];
    uint8_t  saved_volumes[MHP_NUM_TRACKS];
    uint8_t  target_volumes[MHP_NUM_TRACKS];
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    bool     has_snapshot;
} mhp_autojam_t;

const char *mhp_autojam_phase_short(uint8_t phase);

void mhp_autojam_init(mhp_autojam_t *aj);
void mhp_autojam_set_active(mhp_autojam_t *aj, mhp_project_t *proj, bool on);
void mhp_autojam_on_bar(mhp_autojam_t *aj, mhp_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mhp_note_name_pc(uint8_t pc);
const char *mhp_scale_short(uint8_t scale);
const char *mhp_style_name(uint8_t style);
bool        mhp_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mhp_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#endif /* MHP_GEN_H */
