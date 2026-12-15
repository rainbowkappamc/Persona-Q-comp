#include "pq_dsp.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
/* Check the exact shared-memory wire records against the recovered offsets. */
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t u16(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8;}
int main(void){
    uint32_t master[64],source[48];uint8_t *m=(uint8_t *)master,*s=(uint8_t *)source;
    memset(master,0,sizeof(master));memset(source,0xA5,sizeof(source));
    pq_dsp_master(m);assert(u32(m)==0xff0183c0u);assert(u32(m+4)==0x3f800000u);assert(u16(m+16)==2&&u16(m+22)==1);
    pq_dsp_source(s,0x20080000u,3049740,831936,1);
    assert(u32(s)==0x7e6f0010u);assert(u32(s+4)==0x3f800000u&&u32(s+8)==0x3f800000u&&u32(s+52)==0x3f800000u);
    assert(u16(s+160)==1&&u16(s+162)==1&&u16(s+180)==6&&u16(s+190)==1);
    assert(pq_dsp_rotate(u32(s+172))==0x20080000u&&pq_dsp_rotate(u32(s+176))==3049740u);
    assert(u16(s+74)==1&&s[90]==0&&s[91]==1&&u16(s+92)==2);
    assert(pq_dsp_rotate(u32(s+76))==0x20080000u+831936u*4&&pq_dsp_rotate(u32(s+80))==3049740u-831936u);
    pq_dsp_source(s,0x20080000u,3049740,0,1);assert(u16(s+188)==2&&u16(s+74)==0);
    pq_dsp_source(s,0x20080000u,3049740,0,0);assert(u16(s+188)==0&&u16(s+74)==0);
    pq_dsp_source(s,0x20080000u,262144,0,0);pq_dsp_queue(s,0,0x20180000u,262144,2);assert(u16(s+74)==1&&u16(s+92)==2&&pq_dsp_rotate(u32(s+76))==0x20180000u&&pq_dsp_rotate(u32(s+80))==262144&&s[91]==0);pq_dsp_queue(s,1,0x20080000u,1234,3);assert(u16(s+74)==3&&u16(s+112)==3&&pq_dsp_rotate(u32(s+96))==0x20080000u&&pq_dsp_rotate(u32(s+100))==1234);
    /* Exercise a DSP base aligned to 2 bytes but not 4. */
    uint16_t raw[100];uint8_t *half=(uint8_t *)(raw+1);
    memset(raw,0,sizeof(raw));pq_dsp_source(half,0x20080000u,65536u,0,0);
    pq_dsp_queue(half,0,0x200c0000u,65536u,2);
    assert(u32(half+172)==pq_dsp_rotate(0x20080000u));
    assert(u32(half+76)==pq_dsp_rotate(0x200c0000u));
    assert(pq_dsp_read32(half)==u32(half));assert(u16(half+92)==2);
    assert(pq_dsp_range_ok(0x1ff00002u,4608u,0x1ff00000u,0x80000u,3u));
    assert(!pq_dsp_range_ok(0x1ff00001u,4u,0x1ff00000u,0x80000u,3u));
    assert(!pq_dsp_range_ok(0x1ff7fffeu,4u,0x1ff00000u,0x80000u,3u));
    assert(!pq_dsp_range_ok(0x1ff00002u,4u,0x1ff00000u,0x80000u,1u));
    assert(!pq_dsp_range_ok(0x1feffffeu,4u,0x1ff00000u,0x80000u,3u));
    puts("DSP records: stereo PCM16, physical addresses, dirty bits, intro/loop: PASS");return 0;
}
