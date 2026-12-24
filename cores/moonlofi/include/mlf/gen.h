#ifndef MLF_GEN_H
#define MLF_GEN_H

#include "mlf/types.h"

/* Analyze current notes across Bass, Chords, Lead -> infer key, scale & bar chords */
void mlf_analyze_harmony(const mlf_project_t *proj, mlf_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Cozy Lo-Fi composition governed by CAOS (0..100) */
void mlf_gen_full_beat(mlf_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes) of one track, preserving timbre and locking to live harmony */
void mlf_gen_vary_track_pattern(mlf_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre parameters of one track (keep preset + pattern) scaled by CAOS */
void mlf_gen_mutate_track_params(mlf_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable parameters scaled by CAOS (keep pattern) */
void mlf_gen_new_track_preset(mlf_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mlf_gen_clear_track(mlf_project_t *proj, uint8_t track_id);

/* Lo-Fi Tape Auto-Mix (6 GLO tap — starts from existing beat, restores snapshot on OFF)
 * 16-bar Cozy Tape cycle: PKT -> UDW -> RNY -> RET -> JAZ -> VAR */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=PKT, 1=UDW, 2=RNY, 3=RET, 4=JAZ, 5=VAR */
    uint8_t  saved_mutes[MLF_NUM_TRACKS];
    uint8_t  saved_volumes[MLF_NUM_TRACKS];
    uint8_t  target_volumes[MLF_NUM_TRACKS];
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    uint8_t  saved_rev_mix;
    uint8_t  saved_rev_decay;
    bool     has_snapshot;
} mlf_automix_t;

const char *mlf_automix_phase_short(uint8_t phase);

void mlf_automix_init(mlf_automix_t *am);
void mlf_automix_set_active(mlf_automix_t *am, mlf_project_t *proj, bool on);
void mlf_automix_on_bar(mlf_automix_t *am, mlf_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mlf_note_name_pc(uint8_t pc);
const char *mlf_scale_short(uint8_t scale);
const char *mlf_style_name(uint8_t style);
bool        mlf_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mlf_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#endif /* MLF_GEN_H */
