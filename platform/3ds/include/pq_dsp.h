#ifndef PQ_DSP_H
#define PQ_DSP_H
#include <stdint.h>
/* 192-byte source records and 12-byte source status records recovered from
 * 0x467224. Shared-memory fields are DSP little-endian halfword addressed. */
#define PQ_DSP_SOURCE_SIZE 192u
#define PQ_DSP_STATUS_SIZE 12u
uint32_t pq_dsp_rotate(uint32_t value);
void pq_dsp_master(volatile uint8_t *master);
void pq_dsp_source(volatile uint8_t *source,uint32_t physical,uint32_t end,uint32_t loop,uint32_t looping);
void pq_dsp_enable(volatile uint8_t *source,uint32_t enabled);
void pq_dsp_queue(volatile uint8_t*,uint32_t slot,uint32_t physical,uint32_t frames,uint32_t id);
#endif
