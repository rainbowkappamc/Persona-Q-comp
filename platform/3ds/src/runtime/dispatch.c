#include "pq_runtime.h"
#define RD(a,n) r->read(r->ctx,(a),(n))
#define WR(a,n,v) r->write(r->ctx,(a),(n),(v))
#define CALL(a,x,y) r->call(r->ctx,(a),(x),(y))
#define TASK_GLOBAL 0x0058a368u
/* 0x100000: order of direct calls, including the Thumb entry and final tail branch.
 * Boundary calls are not a CPU emulator; unused argument registers are not preserved. */
void pq_entry_dispatch(PqRuntime *r) {
    static const uint32_t targets[]={0x100024,0x1011cc,0x33db58,0x101240,0x100d61,0x101198,0x101220,0x101178,0x101170};
    unsigned i;
    for(i=0;i<sizeof(targets)/sizeof(targets[0]);++i) (void)CALL(targets[i],0,0);
}
/* 0x101354: one runtime poll. Unresolved callees remain explicit. */
uint32_t pq_runtime_poll(PqRuntime *r) {
    static const uint32_t targets[]={0x1015ac,0x101454,0x1015cc,0x101424,0x10164c,0x101590,0x101460,0x10179c};
    unsigned i;
    for(i=0;i<sizeof(targets)/sizeof(targets[0]);++i) (void)CALL(targets[i],0,0);
    return CALL(0x10182c,0,0)!=0;
}
/* 0x10179c: counter at +4, saturating at UINT32_MAX. */
void pq_counter_tick(PqRuntime *r) {
    uint32_t obj=RD(0x005271c0,4), v=RD(obj+4,4);
    if(v!=UINT32_MAX) WR(obj+4,4,v+1);
}
/* 0x103490: original fixed storage range. */
void pq_buffer_init(PqRuntime *r) {
    WR(0x00549034,4,0x00549050); WR(0x00549038,4,0x00569050);
}
/* 0x102fc0: predicate on low three bits. */
uint32_t pq_mode_is_six(PqRuntime *r) { return (RD(0x0058aa30,4)&7u)==6u; }
/* 0x1022ec and 0x10234c: fetch successor before invoking expiry callback. */
static void countdown(PqRuntime *r,uint32_t head,uint32_t field,uint32_t fn) {
    uint32_t node=RD(TASK_GLOBAL+head,4);
    while(node) {
        uint32_t v=RD(node+field,2), old=node;
        if(v) WR(node+field,2,v-1);
        v=RD(node+field,2); node=RD(node+0x3c,4);
        if(!v) (void)CALL(fn,old,0);
    }
}
void pq_countdown_a(PqRuntime *r) { countdown(r,0,0x2c,0x10cb00); }
void pq_countdown_b(PqRuntime *r) { countdown(r,0x0c,0x2e,0x33d1b8); }
/* 0x1034ac: dispatch a task callback; return 0 on the original removal path. */
uint32_t pq_task_step(PqRuntime *r,uint32_t task) {
    uint32_t fn, result;
    if(RD(task+0x1c,4)&0x20u) return 1;
    WR(TASK_GLOBAL+0x2c,4,task);
    fn=RD(task+0x30,4);
    if(fn && fn!=UINT32_MAX) {
        WR(task+0x58,4,0);
        result=CALL(fn,task,0);
        WR(task+0x5c,4,0u-RD(task+0x58,4));
        if(result) {
            WR(task+0x30,4,result);
            if(result==UINT32_MAX && (RD(task+0x1c,4)&15u)==3u) {
                (void)CALL(0x33c8fc,task,0);
                (void)CALL(0x33c8c8,RD(task+0x4c,4),0);
                WR(TASK_GLOBAL+0x2c,4,0); return 0;
            }
        }
    }
    WR(task+0x28,4,RD(task+0x28,4)+1);
    WR(TASK_GLOBAL+0x2c,4,0); return 1;
}
/* 0x102208: task list walk, honoring mutation of the current-node slot. */
void pq_task_dispatch(PqRuntime *r) {
    uint32_t node=RD(TASK_GLOBAL+0x18,4);
    while(node) {
        uint32_t ok, current;
        WR(TASK_GLOBAL+0x30,4,node);
        ok=pq_task_step(r,node); current=RD(TASK_GLOBAL+0x30,4);
        if(ok && current==node) node=RD(node+0x3c,4);
        else if(ok && !current) node=RD(TASK_GLOBAL+0x18,4);
        else if(!ok && !current) node=RD(RD(TASK_GLOBAL+0x18,4)+0x3c,4);
        else node=RD(current+0x3c,4);
    }
}
/* Arithmetic slice of 0x101318..0x101338, not the memory-service calls. */
void pq_memory_layout(uint32_t a,uint32_t b,uint32_t available,uint32_t *base,uint32_t *size) {
    uint32_t reserved=a+b; *base=0x08000000u+reserved; *size=available-reserved;
}
