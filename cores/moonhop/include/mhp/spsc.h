#ifndef MHP_SPSC_H
#define MHP_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MHP_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mhp_atomic_u32_t;
#define MHP_ATOM_INIT(v)     (v)
#define MHP_ATOM_LOAD(a)     (*(a))
#define MHP_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mhp_atomic_u32_t;
#define MHP_ATOM_INIT(v)     (v)
#define MHP_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MHP_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MHP_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mhp_msg_t;

typedef struct {
    mhp_msg_t        buf[MHP_SPSC_CAP];
    mhp_atomic_u32_t head;
    mhp_atomic_u32_t tail;
} mhp_spsc_t;

static inline void mhp_spsc_init(mhp_spsc_t *q)
{
    MHP_ATOM_STORE(&q->head, 0u);
    MHP_ATOM_STORE(&q->tail, 0u);
}

static inline bool mhp_spsc_push(mhp_spsc_t *q, const mhp_msg_t *msg)
{
    uint32_t h = MHP_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MHP_SPSC_CAP - 1u);
    if (next == MHP_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MHP_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mhp_spsc_pop(mhp_spsc_t *q, mhp_msg_t *out)
{
    uint32_t t = MHP_ATOM_LOAD(&q->tail);
    if (t == MHP_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MHP_ATOM_STORE(&q->tail, (t + 1u) & (MHP_SPSC_CAP - 1u));
    return true;
}

#endif /* MHP_SPSC_H */
