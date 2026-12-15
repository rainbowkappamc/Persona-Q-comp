#ifndef PQ_STARTUP_H
#define PQ_STARTUP_H
#include <stddef.h>
#include <stdint.h>
#define PQ_BSS_ADDRESS UINT32_C(0x0059cfec)
#define PQ_BSS_SIZE UINT32_C(0x000be7bc)
#define PQ_REL_CTOR_BEGIN UINT32_C(0x004f0324)
#define PQ_REL_CTOR_END UINT32_C(0x004f0d9c)
#define PQ_ABS_CTOR_BEGIN UINT32_C(0x004f0d9c)
#define PQ_ABS_CTOR_END UINT32_C(0x004f0d9c)
/* Host callbacks preserve guest addresses, including Thumb bit. */
typedef uint32_t (*pq_read32)(void *,uint32_t);
typedef void (*pq_call)(void *,uint32_t);
void pq_clear_bss(uint32_t *begin,uint32_t *end);
void pq_relative_ctors(uint32_t begin,uint32_t end,pq_read32 read,pq_call call,void *ctx);
void pq_absolute_ctors(uint32_t begin,uint32_t end,pq_read32 read,pq_call call,void *ctx);
/* Guest cursor is a 32-bit address, not a host pointer. */
typedef uint16_t (*pq_read16)(void *,uint32_t);
uint16_t pq_read_u16_advance(uint32_t *cursor,pq_read16 read,void *ctx);
#endif
