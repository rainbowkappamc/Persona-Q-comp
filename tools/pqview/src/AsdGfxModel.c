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

/* Original 0017d3b8, 0030b424. Non-ATBC is returned unchanged. */
uint32_t pq_model_container(PqRuntime *r,uint32_t a,uint32_t length_out){
    uint32_t p;static const char sig[]="MDLSIGN";unsigned i;
    if(rd(r,a)!=0x43425441u)return a;
    p=a+rd(r,a+0x14);
    for(i=0;i<7;i++)if(r->read(r->ctx,p+i,1)!=(uint8_t)sig[i])return 0;
    if(length_out)wr(r,length_out,rd(r,p+8));
    return p+0x80;
}
/* Original 0018a880, 001829c4, 00182bf4, 001828f0, 001828b8.
 * Exact output range stores from their leaf constructors. */
static void range(PqRuntime*r,uint32_t out,uint32_t w,uint32_t co,uint32_t po){
    uint32_t a=rd(r,w),n=rd(r,a+co),p=pq_model_relative(r,a+po);
    wr(r,out,p);wr(r,out+4,p+4*n);
}
void pq_model_mesh_span(PqRuntime*r,uint32_t out,uint32_t w){range(r,out,w,180,184);}
void pq_model_attribute_span(PqRuntime*r,uint32_t out,uint32_t w){range(r,out,w,56,60);}
void pq_model_primitive_set_span(PqRuntime*r,uint32_t out,uint32_t w){range(r,out,w,44,48);}
void pq_model_primitive_span(PqRuntime*r,uint32_t out,uint32_t w){range(r,out,w,12,16);}
void pq_model_face_span(PqRuntime*r,uint32_t out,uint32_t w){range(r,out,w,0,4);}
/* 00187920 / 001875d4. */
uint32_t pq_model_descriptor_count(PqRuntime*r,uint32_t w){return rd(r,rd(r,w)+0x28);}
uint32_t pq_model_descriptor(PqRuntime*r,uint32_t w,uint32_t i){return pq_model_relative(r,pq_model_relative(r,rd(r,w)+0x2c)+4*i);}

/* 0048a294..0048a2b8: index address/count fields of PICA draw packet.
 * Caller provides the already resolved byte offset. */
void pq_model_index_fields(PqRuntime*r,uint32_t out,uint32_t face,uint32_t offset){
    uint32_t bytes=rd(r,face+8),type=rd(r,face);
    wr(r,out,offset);wr(r,out+8,bytes);
    if(type==0x1403u){wr(r,out,offset|0x80000000u);wr(r,out+8,bytes>>1);}
}

/* Original 0048a238..0048a24c reads a mode byte and maps 0,1,2 to
 * 4,5,6 (table 004d945c). The forced path uses 0x6010. The caller
 * resolves the physical-buffer offset, as at 0048a284. The following
 * 28 words reproduce 0048a290..0048a3a4, before command-list advance.
 * Unknown mode values are rejected by this checked adapter. */
uint32_t pq_model_draw_packet(PqRuntime*r,uint32_t out,uint32_t face,uint32_t offset,uint32_t force){
    uint32_t mode=r->read(r->ctx,face+4,1),kind,primitive,gate;
    if(!force&&mode>2)return 0;
    kind=force?0x6010u:mode+4u;
    gate=kind==4?0x100u:0;
    primitive=kind==5?0x100u:kind==6?0x200u:0x300u;
    pq_model_index_fields(r,out,face,offset);
    wr(r,out+4,0x000f0227u);wr(r,out+12,0x000f0228u);
    wr(r,out+16,gate);wr(r,out+20,0x00020229u);wr(r,out+24,gate);wr(r,out+28,0x00020253u);
    wr(r,out+32,primitive);wr(r,out+36,0x0002025eu);wr(r,out+40,1);wr(r,out+44,0x000f025fu);
    wr(r,out+48,0);wr(r,out+52,0x00010245u);wr(r,out+56,1);wr(r,out+60,0x000f022fu);
    wr(r,out+64,1);wr(r,out+68,0x00010245u);wr(r,out+72,1);wr(r,out+76,0x000f0231u);
    wr(r,out+80,0);wr(r,out+84,0x0008025eu);wr(r,out+88,0);wr(r,out+92,0x0008025eu);
    wr(r,out+96,1);wr(r,out+100,0x000f0111u);wr(r,out+104,1);wr(r,out+108,0x000f0110u);
    return 1;
}
