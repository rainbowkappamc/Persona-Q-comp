#include "pq_dsp.h"
/* Format and dirty-bit ABI cross-checked against the retail source setup
 * (0x4674D0, 0x467524, 0x467704, 0x46786C) and the standard DSP interface.
 * This is a narrow stereo PCM player, not the full CRI voice manager. */
static void w16(volatile uint8_t *p,uint32_t offset,uint16_t v){*(volatile uint16_t *)(p+offset)=v;}
static void w32(volatile uint8_t *p,uint32_t offset,uint32_t v){*(volatile uint32_t *)(p+offset)=v;}
uint32_t pq_dsp_rotate(uint32_t v){return (v<<16)|(v>>16);}
void pq_dsp_master(volatile uint8_t *m){
    /* Unit volume, two buffers, stereo, soft clipping, no auxiliary buses. */
    w32(m,4,0x3f800000u);w32(m,8,0);w32(m,12,0);
    w16(m,16,2);w16(m,22,1);w16(m,24,0);w16(m,26,0);
    w16(m,28,0x7fff);w16(m,30,0);w16(m,34,0x8000);
    w16(m,36,0);w16(m,38,0);w16(m,40,0);w16(m,42,0);
    w32(m,0,0xff0183c0u);
}
void pq_dsp_source(volatile uint8_t *s,uint32_t physical,uint32_t end,uint32_t loop,uint32_t looping){
    uint32_t i;
    for(i=0;i<PQ_DSP_SOURCE_SIZE;i+=4)w32(s,i,0);
    /* A single interleaved PCM16 stereo voice. DSP address and sample count
     * use the original halfword-swapped representation (0x4677E4..0x467804). */
    w32(s,4,0x3f800000u);w32(s,8,0x3f800000u);w32(s,52,0x3f800000u);
    w16(s,56,0x0102);w16(s,160,1);w16(s,162,1);
    w32(s,172,pq_dsp_rotate(physical));w32(s,176,pq_dsp_rotate(end));
    w16(s,180,6);w16(s,188,(looping&&!loop)?2:0);w16(s,190,1);
    if(looping&&loop){
        /* Slot zero, queued after the original intro/full track. */
        w32(s,76,pq_dsp_rotate(physical+loop*4u));w32(s,80,pq_dsp_rotate(end-loop));
        s[90]=0;s[91]=1;w16(s,92,2);w16(s,74,1);
    }
    w32(s,0,0x7e670010u|(looping&&loop?0x80000u:0));
}

/* Retail 0x4674D0: source enable field and corresponding dirty bit. */
void pq_dsp_enable(volatile uint8_t *s,uint32_t enabled){w16(s,160,(uint16_t)(enabled!=0));w32(s,0,0x10000u);}

/* Original 0x467704 queue record: address, count, PCM flags, sequence ID. */
void pq_dsp_queue(volatile uint8_t *s,uint32_t slot,uint32_t physical,uint32_t frames,uint32_t id){
    uint32_t p=76u+20u*slot,i;if(slot>=4u)return;
    for(i=0;i<20u;i+=4u)w32(s,p+i,0);
    w32(s,p,pq_dsp_rotate(physical));w32(s,p+4,pq_dsp_rotate(frames));w16(s,p+16,(uint16_t)id);
    w16(s,74,(uint16_t)(*(volatile uint16_t *)(s+74)|(1u<<slot)));
    w32(s,0,*(volatile uint32_t *)s|0x80000u);
}
