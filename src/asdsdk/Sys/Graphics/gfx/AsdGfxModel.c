#include "pq_model.h"
static uint32_t rd(PqRuntime *r, uint32_t a){return r->read(r->ctx,a,4);}
static void wr(PqRuntime *r,uint32_t a,uint32_t v){r->write(r->ctx,a,4,v);}
/* 00328358, also 0018ae6c: field-relative pointer, null is zero. */
uint32_t pq_model_relative(PqRuntime *r,uint32_t field){
    uint32_t offset=rd(r,field); return offset ? field+offset : 0;
}
/* 001878f4: CGFX root model count. */
uint32_t pq_model_count(PqRuntime *r,uint32_t wrapper){return rd(r,rd(r,wrapper)+0x1c);}
/* 001874ac: includes 00328358,0030ae2c,0018b340,0030ae00,
 * 00319900,0018ae6c,00309570,0031cbd8,0018a648,0030957c,0018935c.
 * Stack-local wrapper copies are eliminated; no new bounds policy. */
uint32_t pq_model_entry(PqRuntime *r,uint32_t wrapper,uint32_t index){
    uint32_t dict=pq_model_relative(r,rd(r,wrapper)+0x20);
    if(!dict)return 0;
    return pq_model_relative(r,dict+0x28+index*16u);
}
/* 001818d8: flag mapping used by 00180f5c. */
uint32_t pq_model_flags(uint32_t flags){
    uint32_t out=0;
    if(flags&0x10000u)out=0x20;
    if(flags&0x20000u)out|=0x40;
    if(flags&0x40000u)out|=0x80;
    if(flags&0x80000u)out|=0x200;
    if(flags&0x200000u)out|=0x400;
    return out;
}
/* 0033a8b8: 3x4 identity, exact IEEE754 bit patterns and store order. */
void pq_model_identity(PqRuntime *r,uint32_t a){
    wr(r,a+40,0x3f800000);wr(r,a+20,0x3f800000);wr(r,a,0x3f800000);
    wr(r,a+12,0);wr(r,a+28,0);wr(r,a+44,0);wr(r,a+8,0);wr(r,a+4,0);
    wr(r,a+24,0);wr(r,a+16,0);wr(r,a+36,0);wr(r,a+32,0);
}
/* 001809cc: scale, identity, flags, sentinels, constant. Not a full ctor. */
void pq_model_record_init(PqRuntime *r,uint32_t a){
    uint32_t flags;
    wr(r,a+0x60,0x3f800000);wr(r,a+0x64,0x3f800000);wr(r,a+0x68,0x3f800000);
    pq_model_identity(r,a+0x30);
    flags=rd(r,a);wr(r,a+0x70,0);wr(r,a,flags|6u);
    wr(r,a+0x6c,0xffffffffu);wr(r,a+0x7c,0x3f99999au);
}

/* Original ARM 00187950, 00187670, 00187910, 001875a4, 0018bfd0.
 * Wrapper helper calls collapsed, field-relative addresses unchanged. */
uint32_t pq_model_shape_count(PqRuntime *r,uint32_t w){return rd(r,rd(r,w)+0xc4);}
uint32_t pq_model_shape(PqRuntime *r,uint32_t w,uint32_t i){return pq_model_relative(r,pq_model_relative(r,rd(r,w)+0xc8)+4*i);}
uint32_t pq_shape_attribute_count(PqRuntime *r,uint32_t w){return rd(r,rd(r,w)+0x38);}
uint32_t pq_shape_attribute(PqRuntime *r,uint32_t w,uint32_t i){return pq_model_relative(r,pq_model_relative(r,rd(r,w)+0x3c)+4*i);}
uint32_t pq_model_mesh_count(PqRuntime *r,uint32_t w){return rd(r,rd(r,w)+0xb4);}
