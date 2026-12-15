#include <stdint.h>
#include "pq_startup.h"
#include "pq_runtime.h"
#include "pq_assets.h"
#include "pq_texture.h"
#include "pq_display.h"
extern volatile uint32_t pq_service_list, pq_arglist, pq_runflags;
volatile uint32_t pq_assets_result = 0xffffffffu;
volatile uint32_t pq_assets_count = 0;
volatile uint32_t pq_texture_result = 0xffffffffu;
volatile uint32_t pq_texture_hashes[3];
/* Native 3DS service interface, no SDK library or game assets. */
volatile uint32_t pq_smoke_result = 0x50510000u;
volatile uint32_t pq_graphics_result = 0xffffffffu;
static volatile uint32_t *ipc(void) {
    uintptr_t tls;
    __asm__ volatile("mrc p15,0,%0,c13,c0,3" : "=r"(tls));
    return (volatile uint32_t *)(tls + 0x80u);
}
static uint32_t connect_port(uint32_t *out, const char *name) {
    register uint32_t a __asm__("r0") = 0;
    register uintptr_t b __asm__("r1") = (uintptr_t)name;
    __asm__ volatile("svc 0x2d" : "+r"(a), "+r"(b) : : "r2", "r3", "r12", "lr", "cc", "memory");
    *out = (uint32_t)b; return a;
}
static uint32_t send(uint32_t handle) {
    register uint32_t a __asm__("r0") = handle;
    __asm__ volatile("svc 0x32" : "+r"(a) : : "r1", "r2", "r3", "r12", "lr", "cc", "memory");
    return a ? a : ipc()[1];
}
static void sleep_ns(uint32_t ns) {
    register uint32_t a __asm__("r0") = ns;
    register uint32_t b __asm__("r1") = 0;
    __asm__ volatile("svc 0x0a" : "+r"(a), "+r"(b) : : "r2", "r3", "r12", "lr", "cc", "memory");
}
static void sleep_thread(void) { sleep_ns(1000000000u); }
/* Homebrew loaders may supply already initialized service sessions in _prm. */
static uint32_t provided_service(const char *name) {
    const uint32_t *list=(const uint32_t *)(uintptr_t)pq_service_list;
    uint32_t i,j,count;
    if(!list) return 0;
    count=list[0]; if(count>64) return 0;
    for(i=0;i<count;i++) {
        const unsigned char *p=(const unsigned char *)(list+1+3*i);
        for(j=0;j<8 && p[j]==(unsigned char)name[j];j++) if(!p[j]) break;
        if(j==8 || (!p[j] && !name[j])) return list[3+3*i];
    }
    return 0;
}
static uint32_t get_service(uint32_t srv, const char *name, uint32_t *handle) {
    volatile uint32_t *c = ipc(); uint32_t i, n=0, words[2]={0,0}, r;
    *handle=provided_service(name); if(*handle) return 0;
    if(!srv) return 0x50510003u;
    for (i=0; i<8 && name[i]; ++i) { words[i/4] |= (uint32_t)(unsigned char)name[i] << (8*(i%4)); ++n; }
    c[0]=0x00050100u; c[1]=words[0]; c[2]=words[1]; c[3]=n; c[4]=0;
    r=send(srv); if (!r) *handle=c[3]; return r;
}
/* Minimal launch handshake; full HOME/suspend lifecycle is not implemented. */
static uint32_t applet_start(uint32_t srv) {
    uint32_t apt=0,r,i; volatile uint32_t *c=ipc();
    uint32_t parameter[256];
    r=get_service(srv,"APT:U",&apt); if(r) return r;
    c[0]=0x00010040u; c[1]=0; r=send(apt); if(r) return r;
    c[0]=0x00020080u; c[1]=0x300; c[2]=0; r=send(apt); if(r) return r;
    c[0]=0x00030040u; c[1]=0; r=send(apt); if(r) return r;
    c[0]=0x00430040u; c[1]=0x300; r=send(apt); if(r) return r;
    for(i=0;i<10;i++) {
        c[0x40]=(sizeof(parameter)<<14)|2u;
        c[0x41]=(uint32_t)(uintptr_t)parameter;
        c[0]=0x000d0080u; c[1]=0x300; c[2]=sizeof(parameter);
        r=send(apt); if(!r && c[3]==1) break;
        sleep_thread();
    }
    return 0;
}
static uint32_t srv_start(uint32_t *srv) {
    uint32_t r=connect_port(srv,"srv:"); volatile uint32_t *c;
    if(r) { *srv=0; return r; }
    c=ipc(); c[0]=0x00010002u; c[1]=0x20; c[2]=0;
    r=send(*srv); if(r) *srv=0;
    return r;
}
/* Native LCD presentation using GSP relay and linear-memory framebuffers.
 * The GPU reads RGB8 surfaces in rotated LCD memory order. */
static uint32_t gsp_handle, gsp_event, gsp_thread;
static volatile uint8_t *gsp_shared;
static uint8_t *top_fb, *bottom_fb;
static uint32_t alloc_linear(uint32_t *out,uint32_t size) {
    register uint32_t a __asm__("r0")=0x10003u;
    register uint32_t b __asm__("r1")=0;
    register uint32_t c __asm__("r2")=0;
    register uint32_t d __asm__("r3")=size;
    register uint32_t e __asm__("r4")=3;
    __asm__ volatile("svc 0x01" : "+r"(a), "+r"(b), "+r"(c), "+r"(d), "+r"(e) : : "r12","lr","cc","memory");
    *out=b;return a;
}
static uint32_t create_event(uint32_t *out) {
    register uint32_t a __asm__("r0")=0;
    register uint32_t b __asm__("r1")=0;
    __asm__ volatile("svc 0x17" : "+r"(a), "+r"(b) : : "r2","r3","r12","lr","cc","memory");
    *out=b;return a;
}
static uint32_t map_shared(uint32_t handle) {
    register uint32_t a __asm__("r0")=handle;
    register uint32_t b __asm__("r1")=0x10000000u;
    register uint32_t c __asm__("r2")=3;
    register uint32_t d __asm__("r3")=0x10000000u;
    __asm__ volatile("svc 0x1f" : "+r"(a), "+r"(b), "+r"(c), "+r"(d) : : "r12","lr","cc","memory");
    return a;
}
static void drain_relay(void) {
    volatile uint32_t *q=(volatile uint32_t *)(gsp_shared+gsp_thread*0x40u);
    uint32_t old,status,next,zero=0;
    /* Consume pending interrupts, retaining the producer's ring position. */
    do {
        __asm__ volatile("ldrex %0,[%1]" : "=&r"(old) : "r"(q) : "memory");
        next=old&255u;next+=(old>>8)&255u;
        while(next>=0x34u) next-=0x34u;
        next=(old&0xff000000u)|next;
        __asm__ volatile("strex %0,%2,[%1]" : "=&r"(status) : "r"(q),"r"(next) : "memory");
    } while(status);
    __asm__ volatile("mcr p15,0,%0,c7,c10,5" : : "r"(zero) : "memory");
    { register uint32_t h __asm__("r0")=gsp_event;
      __asm__ volatile("svc 0x19" : "+r"(h) : : "r1","r2","r3","r12","lr","cc","memory"); }
}
static uint32_t display_start(uint32_t srv) {
    uint32_t r,address,shared;volatile uint32_t *c=ipc();
    if(!pq_service_list && !pq_arglist && !pq_runflags) (void)applet_start(srv);
    r=get_service(srv,"gsp::Gpu",&gsp_handle);if(r) return r;
    c[0]=0x00160042u;c[1]=0;c[2]=0;c[3]=0xffff8001u;
    r=send(gsp_handle);if(r) return r;
    /* Do not force black before the framebuffer and assets are ready. */
    r=create_event(&gsp_event);if(r) return r;
    c[0]=0x00130042u;c[1]=1;c[2]=0;c[3]=gsp_event;
    r=send(gsp_handle);if(r && r!=0x2a07u) return r;
    gsp_thread=c[2]&255u;shared=c[4];if(gsp_thread>3u || !shared) return 0x50510009u;
    r=map_shared(shared);if(r) return r;
    gsp_shared=(volatile uint8_t *)0x10000000u;
    /* 0x47000 top allocation, 0x39000 bottom allocation; separate pages. */
    r=alloc_linear(&address,0x80000u);if(r) return r;
    top_fb=(uint8_t *)(uintptr_t)address;bottom_fb=top_fb+0x47000u;
    return 0;
}
static uint32_t present_one(uint32_t screen,uint8_t *fb,uint32_t width) {
    volatile uint32_t *c=ipc();volatile uint8_t *header;
    volatile uint32_t *info;uint32_t r,slot,zero=0;
    c[0]=0x00080082u;c[1]=(uint32_t)(uintptr_t)fb;c[2]=width*240u*3u;c[3]=0;c[4]=0xffff8001u;
    r=send(gsp_handle);if(r) return r;
    header=gsp_shared+0x200u+gsp_thread*0x80u+screen*0x40u;
    slot=1u-(header[0]&1u);info=(volatile uint32_t *)(header+4u+slot*28u);
    info[0]=0;info[1]=(uint32_t)(uintptr_t)fb;info[2]=info[1];info[3]=720;
    info[4]=screen?0x101u:0x141u;info[5]=info[0];info[6]=0;
    __asm__ volatile("mcr p15,0,%0,c7,c10,4" : : "r"(zero) : "memory");
    /* No competing producer: publish both index and dirty flag together. */
    { volatile uint32_t *h=(volatile uint32_t *)header;uint32_t old,status,newval;
      do { __asm__ volatile("ldrex %0,[%1]" : "=&r"(old) : "r"(h) : "memory");
           newval=(old&0xffff0000u)|0x100u|slot;
           __asm__ volatile("strex %0,%2,[%1]" : "=&r"(status) : "r"(h),"r"(newval) : "memory");
      } while(status); }
    return 0;
}
static uint32_t display_show(void) {
    volatile uint32_t *c=ipc();uint32_t r;
    r=present_one(0,top_fb,400);if(r) return r;
    r=present_one(1,bottom_fb,320);if(r) return r;
    /* Give the relay time to latch both framebuffer descriptors. If the
     * shared-memory notification has not been consumed, use the synchronous
     * GSP buffer-swap interface for the same descriptors. */
    { uint32_t i,screen; for(i=0;i<8;i++){sleep_ns(16666667u);drain_relay();}
      for(screen=0;screen<2;screen++) {
        volatile uint8_t *h=gsp_shared+0x200u+gsp_thread*0x80u+screen*0x40u;
        if(h[1]) {
          volatile uint32_t *info=(volatile uint32_t *)(h+4u+(h[0]&1u)*28u);
          c[0]=0x00050200u;c[1]=screen;
          for(i=0;i<7;i++)c[2+i]=info[i];
          r=send(gsp_handle);if(r)return r;
        }
      }
    }
    c[0]=0x000b0040u;c[1]=0;return send(gsp_handle);
}
static int runtime_smoke(void) {
    uint32_t words[4]={1,2,3,4}, base,size;
    pq_clear_bss(words+1,words+3);
    pq_memory_layout(0x10000,0x100000,0x2000000,&base,&size);
    return words[0]==1 && words[1]==0 && words[2]==0 && words[3]==4 && base==0x08110000 && size==0x01ef0000;
}
/* FS:USER, SDMC archive 9; ASCII paths are resolved by the archive service. */
static uint32_t sd_read(void *ctx, uint32_t offset, void *dst, uint32_t bytes) {
    volatile uint32_t *c=ipc(); uint32_t r, n;
    unsigned char *p=dst;
    while(bytes) {
        n=bytes>65536u?65536u:bytes;
        c[0]=0x080200c2u; c[1]=offset; c[2]=0; c[3]=n;
        c[4]=(n<<4)|12u; c[5]=(uint32_t)(uintptr_t)p;
        r=send(*(uint32_t *)ctx); if(r) return r;
        if(c[2]!=n) return 0x50510004u;
        p+=n; offset+=n; bytes-=n;
    }
    return 0;
}
/* Read one unchanged texture member at a time; reuse the same buffers. */
static uint8_t texture_input[65792];
static uint8_t texture_rgba[512u*256u*4u];
static uint32_t texture_smoke(const PqAssets *a) {
    static const char *const paths[]={"battle/panel/bustup/btl_face_001.ctpk","effect/be_0001.stex","font/f09_001.tmx"};
    static const uint32_t expected[]={0x2819b77cu,0xa175ddbeu,0x875590a7u};
    PqAssetEntry e; PqTextureInfo info; uint32_t j,k,r,hash;
    for(j=0;j<3;j++) {
        r=pq_assets_find(a,paths[j],&e); if(r) return r;
        if(e.size>sizeof(texture_input)) return PQ_TEX_CAPACITY;
        r=pq_assets_read(a,&e,0,texture_input,e.size); if(r) return r;
        r=(uint32_t)pq_texture_info(texture_input,e.size,0,&info); if(r) return r;
        r=(uint32_t)pq_texture_decode(texture_input,e.size,0,texture_rgba,sizeof(texture_rgba)); if(r) return r;
        hash=2166136261u;
        for(k=0;k<info.width*info.height*4u;k++) hash=(hash^texture_rgba[k])*16777619u;
        pq_texture_hashes[j]=hash;
        if(hash!=expected[j]) return 0x50510008u;
    }
    return 0;
}
static uint32_t display_assets(const PqAssets *a) {
    static const char *const paths[]={"title/fiction.ctpk","battle/panel/bokosuka/cutin_001.ctpk"};
    PqAssetEntry e;PqTextureInfo info;uint32_t j,r;
    for(j=0;j<2;j++) {
        r=pq_assets_find(a,paths[j],&e);if(r) return r;
        if(e.size>sizeof(texture_input)) return PQ_TEX_CAPACITY;
        r=pq_assets_read(a,&e,0,texture_input,e.size);if(r) return r;
        r=(uint32_t)pq_texture_info(texture_input,e.size,0,&info);if(r) return r;
        if(info.width!=(j?256u:512u)||info.height!=256u) return PQ_TEX_INVALID;
        r=(uint32_t)pq_texture_decode(texture_input,e.size,0,texture_rgba,sizeof(texture_rgba));if(r) return r;
        /* The disclaimer's lettering is centered at (200,128) in the padded
         * 512x256 texture. Keep the original texels and center vertically. */
        if(!j) pq_display_native_region(top_fb,400u,texture_rgba,info.width,info.height,0u,8u,0u);
        else pq_display_compose(bottom_fb,320u,texture_rgba,info.width,info.height,240u,240u,180u);
    }
    return 0;
}
static uint32_t assets_smoke(uint32_t srv) {
    char path[1040]; char marker[4]; static const char empty[]=""; static const uint32_t self_path[3]={0,0,0};
    uint32_t fs=0,file=0,r,n=0,size,base,length; uint32_t internal=!pq_service_list && !pq_arglist && !pq_runflags; volatile uint32_t *c=ipc();
    PqAssets a; PqAssetEntry e;
    const uint32_t *args=(const uint32_t *)(uintptr_t)pq_arglist;
    const char *argv0=args && args[0] ? (const char *)(args+1) : (const char *)0;
    if(internal) n=sizeof(self_path); else { r=pq_assets_path(path,sizeof(path),argv0); if(r) return r; while(path[n]) n++; n++; }
    r=get_service(srv,"fs:USER",&fs); if(r) return r;
    if(!provided_service("fs:USER")) {
        c[0]=0x08010002u; c[1]=0x20; c[2]=0;
        r=send(fs); if(r) return r;
    }
    c[0]=0x08030204u; c[1]=0; c[2]=internal?3u:9u; c[3]=1; c[4]=1;
    c[5]=internal?2u:3u; c[6]=n; c[7]=1; c[8]=0;
    c[9]=(1u<<14)|0x802u; c[10]=(uint32_t)(uintptr_t)empty;
    c[11]=(n<<14)|2u; c[12]=(uint32_t)(uintptr_t)(internal?(const void *)self_path:(const void *)path);
    r=send(fs); if(r) return r; file=c[3];
    c[0]=0x08040000u; r=send(file); size=c[2];
    if(!r && c[3]) r=0x50510005u;
    if(!r && internal) { r=pq_romfs_cpk(&file,sd_read,size,&base,&length); if(!r) r=pq_cpk_open(&a,&file,sd_read,length,base); }
    else if(!r) r=pq_assets_open(&a,&file,sd_read,size);
    if(!r) { pq_assets_count=a.count; r=pq_assets_find(&a,"boot.bin",&e); }
    if(!r && e.size!=sizeof(marker)) r=0x50510006u;
    if(!r) r=pq_assets_read(&a,&e,0,marker,sizeof(marker));
    if(!r && (marker[0]!='P'||marker[1]!='Q'||marker[2]!='O'||marker[3]!='K')) r=0x50510007u;
    if(!r) { pq_texture_result=texture_smoke(&a); if(top_fb && bottom_fb) { r=display_assets(&a); } }
    c[0]=0x08080000u; (void)send(file);
    { register uint32_t h __asm__("r0")=file;
      __asm__ volatile("svc 0x23" : "+r"(h) : : "r1","r2","r3","r12","lr","cc","memory"); }
    return r;
}
void pq_main(void) {
    uint32_t srv=0;
    pq_smoke_result=runtime_smoke()?0x50515331u:0xBAD00001u;
    (void)srv_start(&srv);
    pq_graphics_result=display_start(srv);
    pq_assets_result=assets_smoke(srv);
    if(!pq_graphics_result) {
        if(pq_assets_result) {
            pq_display_error(top_fb,400,pq_assets_result);
            pq_display_error(bottom_fb,320,pq_assets_result);
        }
        pq_graphics_result=display_show();
    }
    for (;;) { sleep_thread(); if(gsp_shared) drain_relay(); }
}
