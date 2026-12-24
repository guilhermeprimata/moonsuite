#ifndef MD_SPSC_H
#define MD_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t          *buf;
    uint32_t          elem_size;
    uint32_t          cap;
    volatile uint32_t head;
    volatile uint32_t tail;
} md_spsc_t;

static inline void md_spsc_init(md_spsc_t *q, void *storage, uint32_t elem_size, uint32_t cap)
{
    q->buf = (uint8_t *)storage;
    q->elem_size = elem_size;
    q->cap = cap;
    q->head = 0u;
    q->tail = 0u;
}

static inline bool md_spsc_push(md_spsc_t *q, const void *elem)
{
    uint32_t h = q->head;
    uint32_t next = (h + 1u) % q->cap;
    if (next == q->tail) return false;
    uint8_t *dst = q->buf + h * q->elem_size;
    const uint8_t *src = (const uint8_t *)elem;
    for (uint32_t i = 0u; i < q->elem_size; ++i) dst[i] = src[i];
    q->head = next;
    return true;
}

static inline bool md_spsc_pop(md_spsc_t *q, void *out_elem)
{
    uint32_t t = q->tail;
    if (t == q->head) return false;
    const uint8_t *src = q->buf + t * q->elem_size;
    uint8_t *dst = (uint8_t *)out_elem;
    for (uint32_t i = 0u; i < q->elem_size; ++i) dst[i] = src[i];
    q->tail = (t + 1u) % q->cap;
    return true;
}

#ifdef __cplusplus
}
#endif

#endif /* MD_SPSC_H */
