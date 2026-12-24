#ifndef MNA_GEN_H
#define MNA_GEN_H

#include "mna/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Analyze current notes across ACID A, ACID B, and RAVE HI -> infer key, scale & bar anchors */
void mna_analyze_harmony(const mna_project_t *proj, mna_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Acid Club composition governed by CAOS (0..100) */
void mna_gen_full_track(mna_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes/accents/slides) of one track, locking to live harmony */
void mna_gen_vary_track_pattern(mna_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre macros of one track (keep preset + pattern) via CAOS */
void mna_gen_mutate_track_params(mna_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable macros via CAOS (keep pattern) */
void mna_gen_new_track_preset(mna_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mna_gen_clear_track(mna_project_t *proj, uint8_t track_id);

/* Authentic 16-Bar Acid DJ Auto-Mix Arranger (6 GLO tap — starts from existing beat!) */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=HYP, 1=RIS, 2=BRK, 3=SLM, 4=A/B, 5=DUB, 6=VAR */
    uint8_t  saved_mutes[MNA_NUM_TRACKS];
    uint8_t  saved_volumes[MNA_NUM_TRACKS];
    uint8_t  target_volumes[MNA_NUM_TRACKS];
    uint8_t  saved_acid_a_cut;
    uint8_t  saved_acid_a_res;
    uint8_t  saved_acid_b_cut;
    uint8_t  saved_acid_b_res;
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    bool     has_snapshot;
} mna_automix_t;

const char *mna_automix_phase_short(uint8_t phase);
void        mna_automix_init(mna_automix_t *am);
void        mna_automix_set_active(mna_automix_t *am, mna_project_t *proj, bool on);
void        mna_automix_on_bar(mna_automix_t *am, mna_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mna_note_name_pc(uint8_t pc);
const char *mna_scale_short(uint8_t scale);
const char *mna_style_name(uint8_t style);
bool        mna_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mna_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#ifdef __cplusplus
}
#endif

#endif /* MNA_GEN_H */
