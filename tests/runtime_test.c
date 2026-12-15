#include "pq_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { uint32_t a,v; unsigned n; } Cell;
typedef struct { Cell m[128]; unsigned used; uint32_t calls[64],args[64]; unsigned count; uint32_t answer; } State;
static uint32_t rd(void *ctx,uint32_t a,unsigned n) {
    State *s=ctx; unsigned i; for(i=0;i<s->used;i++) if(s->m[i].a==a && s->m[i].n==n) return s->m[i].v; return 0;
}
static void wr(void *ctx,uint32_t a,unsigned n,uint32_t v) {
    State *s=ctx; unsigned i; for(i=0;i<s->used;i++) if(s->m[i].a==a && s->m[i].n==n) break;
    assert(i<128); if(i==s->used) s->used++; s->m[i]=(Cell){a,v,n};
}
static uint32_t call(void *ctx,uint32_t fn,uint32_t a,uint32_t b) {
    State *s=ctx; (void)b; assert(s->count<64); s->calls[s->count]=fn; s->args[s->count++]=a;
    if(fn==0x2001) { wr(ctx,a+0x58,4,5); return s->answer; }
    if(fn==0x10182c) return s->answer;
    return 0;
}
int main(void) {
    State s={0}; PqRuntime r={&s,rd,wr,call}; uint32_t base,size;
    pq_entry_dispatch(&r); assert(s.count==9 && s.calls[0]==0x100024 && s.calls[4]==0x100d61 && s.calls[8]==0x101170);
    s.count=0; s.answer=3; assert(pq_runtime_poll(&r)==1 && s.count==9 && s.calls[8]==0x10182c);
    wr(&s,0x5271c0,4,0x1000); wr(&s,0x1004,4,UINT32_MAX-1); pq_counter_tick(&r); pq_counter_tick(&r); assert(rd(&s,0x1004,4)==UINT32_MAX);
    pq_buffer_init(&r); assert(rd(&s,0x549034,4)==0x549050 && rd(&s,0x549038,4)==0x569050);
    wr(&s,0x58aa30,4,0xfe); assert(pq_mode_is_six(&r)==1); wr(&s,0x58aa30,4,7); assert(pq_mode_is_six(&r)==0);
    wr(&s,0x58a368,4,0x1000); wr(&s,0x102c,2,2); wr(&s,0x103c,4,0x1100); wr(&s,0x112c,2,1);
    s.count=0; pq_countdown_a(&r); assert(rd(&s,0x102c,2)==1 && rd(&s,0x112c,2)==0 && s.count==1 && s.args[0]==0x1100);
    wr(&s,0x58a374,4,0x1100); wr(&s,0x112e,2,0); s.count=0; pq_countdown_b(&r); assert(s.count==1 && s.calls[0]==0x33d1b8);
    wr(&s,0x101c,4,0x20); assert(pq_task_step(&r,0x1000)==1); assert(rd(&s,0x1028,4)==0);
    wr(&s,0x101c,4,0); wr(&s,0x1030,4,0x2001); s.answer=0x3001; assert(pq_task_step(&r,0x1000)==1);
    assert(rd(&s,0x1030,4)==0x3001 && rd(&s,0x105c,4)==UINT32_MAX-4 && rd(&s,0x1028,4)==1);
    wr(&s,0x1030,4,0x2001); wr(&s,0x101c,4,3); s.answer=UINT32_MAX; s.count=0; assert(pq_task_step(&r,0x1000)==0 && s.count==3 && s.calls[1]==0x33c8fc && s.calls[2]==0x33c8c8);
    wr(&s,0x101c,4,0); wr(&s,0x1030,4,0); wr(&s,0x58a380,4,0x1000); pq_task_dispatch(&r); assert(rd(&s,0x1028,4)==2 && rd(&s,0x1128,4)==1);
    pq_memory_layout(0x10000,0x100000,0x2000000,&base,&size); assert(base==0x08110000 && size==0x01ef0000);
    puts("runtime: PASS"); return 0;
}
