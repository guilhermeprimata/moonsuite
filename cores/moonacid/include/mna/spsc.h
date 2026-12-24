#ifndef MNA_SPSC_H
#define MNA_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MNA_TARGET_FM1) || defined(__pi32v2__) || defined(__PI32V2__)
/* Freestanding single-core pi32v2: compiler barrier + volatile index ordering */
typedef volatile uint32_t mna_atomic_u32_t;
static inline uint32_t mna_atom_load_u32(mna_atomic_u32_t *p)
{
    __asm__ volatile("" ::: "memory");
    return *p;
}
static inline void mna_atom_store_u32(mna_atomic_u32_t *p, uint32_t v)
{
    __asm__ volatile("" ::: "memory");
    *p = v;
    __asm__ volatile("" ::: "memory");
}
#define MNA_ATOM_INIT(p, v)  (*(p) = (v))
#define MNA_ATOM_LOAD(p)     mna_atom_load_u32((p))
#define MNA_ATOM_STORE(p, v) mna_atom_store_u32((p), (v))
#else
#include <stdatomic.h>
typedef atomic_uint mna_atomic_u32_t;
#define MNA_ATOM_INIT(p, v)  atomic_init((p), (v))
#define MNA_ATOM_LOAD(p)     atomic_load_explicit((p), memory_order_acquire)
#define MNA_ATOM_STORE(p, v) atomic_store_explicit((p), (v), memory_order_release)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Lock-free Single-Producer Single-Consumer ring buffer for fixed-size items.
 * Capacity must be a power of two. Safe for UI <-> Audio communication. */
typedef struct {
    uint8_t         *buffer;
    uint32_t         elem_size;
    uint32_t         mask;
    mna_atomic_u32_t head; /* written by producer */
    mna_atomic_u32_t tail; /* written by consumer */
} mna_spsc_t;

static inline bool mna_spsc_init(mna_spsc_t *q, void *storage,
                                 uint32_t elem_size, uint32_t capacity_pow2)
{
    if (!q || !storage || elem_size == 0u || capacity_pow2 < 2u) {
        return false;
    }
    if ((capacity_pow2 & (capacity_pow2 - 1u)) != 0u) {
        return false;
    }
    q->buffer = (uint8_t *)storage;
    q->elem_size = elem_size;
    q->mask = capacity_pow2 - 1u;
    MNA_ATOM_INIT(&q->head, 0u);
    MNA_ATOM_INIT(&q->tail, 0u);
    return true;
}

static inline bool mna_spsc_push(mna_spsc_t *q, const void *elem)
{
    uint32_t head = MNA_ATOM_LOAD(&q->head);
    uint32_t tail = MNA_ATOM_LOAD(&q->tail);
    if (((head - tail) & q->mask) == q->mask) {
        return false; /* full (capacity - 1 usable slots) */
    }
    uint32_t idx = head & q->mask;
    const uint8_t *src = (const uint8_t *)elem;
    uint8_t *dst = q->buffer + (size_t)idx * q->elem_size;
    for (uint32_t i = 0; i < q->elem_size; ++i) {
        dst[i] = src[i];
    }
    MNA_ATOM_STORE(&q->head, head + 1u);
    return true;
}

static inline bool mna_spsc_pop(mna_spsc_t *q, void *out_elem)
{
    uint32_t tail = MNA_ATOM_LOAD(&q->tail);
    uint32_t head = MNA_ATOM_LOAD(&q->head);
    if (head == tail) {
        return false; /* empty */
    }
    uint32_t idx = tail & q->mask;
    const uint8_t *src = q->buffer + (size_t)idx * q->elem_size;
    uint8_t *dst = (uint8_t *)out_elem;
    for (uint32_t i = 0; i < q->elem_size; ++i) {
        dst[i] = src[i];
    }
    MNA_ATOM_STORE(&q->tail, tail + 1u);
    return true;
}

static inline uint32_t mna_spsc_count(const mna_spsc_t *q)
{
    uint32_t head = MNA_ATOM_LOAD((mna_atomic_u32_t *)&q->head);
    uint32_t tail = MNA_ATOM_LOAD((mna_atomic_u32_t *)&q->tail);
    return head - tail;
}

#ifdef __cplusplus
}
#endif

#endif /* MNA_SPSC_H */
