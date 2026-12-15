#ifndef PQ_DSP_H
#define PQ_DSP_H
#include <stdint.h>
/* 192-byte source records and 12-byte source status records recovered from
 * 0x467224. Shared-memory fields are DSP little-endian halfword addressed. */
#define PQ_DSP_SOURCE_SIZE 192u
#define PQ_DSP_STATUS_SIZE 12u
/* DSP RAM is halfword-addressed. Use volatile halfword transfers. */
static inline uint32_t pq_dsp_read32(const volatile uint8_t *p){
    const volatile uint16_t *h=(const volatile uint16_t *)p;
    uint32_t lo=h[0],hi=h[1];return lo|(hi<<16);
}
static inline void pq_dsp_write32(volatile uint8_t *p,uint32_t v){
    volatile uint16_t *h=(volatile uint16_t *)p;
    h[0]=(uint16_t)v;h[1]=(uint16_t)(v>>16);
}
static inline uint32_t pq_dsp_range_ok(uint32_t addr,uint32_t size,uint32_t base,uint32_t length,uint32_t perm){
    return !(addr&1u)&&size&&addr>=base&&addr-base<length&&size<=length-(addr-base)&&(perm&3u)==3u;
}
uint32_t pq_dsp_rotate(uint32_t value);
void pq_dsp_master(volatile uint8_t *master);
void pq_dsp_source(volatile uint8_t *source,uint32_t physical,uint32_t end,uint32_t loop,uint32_t looping);
void pq_dsp_enable(volatile uint8_t *source,uint32_t enabled);
void pq_dsp_queue(volatile uint8_t*,uint32_t slot,uint32_t physical,uint32_t frames,uint32_t id);
#endif
