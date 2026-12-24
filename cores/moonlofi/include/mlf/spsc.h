#ifndef MLF_SPSC_H
#define MLF_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MLF_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mlf_atomic_u32_t;
#define MLF_ATOM_INIT(v)     (v)
#define MLF_ATOM_LOAD(a)     (*(a))
#define MLF_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mlf_atomic_u32_t;
#define MLF_ATOM_INIT(v)     (v)
#define MLF_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MLF_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MLF_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mlf_msg_t;

typedef struct {
    mlf_msg_t        buf[MLF_SPSC_CAP];
    mlf_atomic_u32_t head;
    mlf_atomic_u32_t tail;
} mlf_spsc_t;

static inline void mlf_spsc_init(mlf_spsc_t *q)
{
    MLF_ATOM_STORE(&q->head, 0u);
    MLF_ATOM_STORE(&q->tail, 0u);
}

static inline bool mlf_spsc_push(mlf_spsc_t *q, const mlf_msg_t *msg)
{
    uint32_t h = MLF_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MLF_SPSC_CAP - 1u);
    if (next == MLF_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MLF_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mlf_spsc_pop(mlf_spsc_t *q, mlf_msg_t *out)
{
    uint32_t t = MLF_ATOM_LOAD(&q->tail);
    if (t == MLF_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MLF_ATOM_STORE(&q->tail, (t + 1u) & (MLF_SPSC_CAP - 1u));
    return true;
}

#endif /* MLF_SPSC_H */
