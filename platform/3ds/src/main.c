#include <stdint.h>
#include "pq_startup.h"
#include "pq_runtime.h"
#include "pq_assets.h"
#include "pq_texture.h"
#include "pq_display.h"
#include "pq_audio.h"
#include "pq_dsp.h"
#include "pq_debug.h"
#include "pqview_model.h"
#define MISSING 0x50510002u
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
static uint8_t *debug_fb, *debug_back, *top_back, *blank_fb;
static uint8_t *visible_fb[2];
static uint64_t last_swap[2];
static volatile uint32_t *hid_shared;
volatile uint32_t pq_debug_result=0xffffffffu, pq_debug_opened, pq_debug_music=1, pq_debug_graphics=1, pq_game_pressed;
static PqDebug debug_menu;
static PqDebugEntry catalogs[3][PQ_DEBUG_MAX_ENTRIES];
static uint32_t music_select(uint32_t index);
static uint32_t music_stop(void);
static uint32_t graphic_select(uint32_t index);
static uint32_t model_select(uint32_t index);
static void model_tick(void);
static uint32_t music_start(uint32_t srv,const PqAssets *assets);
static uint32_t service_manager,lightweight,fatal_shown;
static const char *fatal_asset;
static ViewModel model;
static ViewCamera camera;
static uint8_t *model_pages[2];
static uint32_t model_pixels[200u*120u];
static uint64_t model_last;
static uint32_t model_dirty;
static uint32_t required_find(const PqAssets *a,const char *path,PqAssetEntry *e){uint32_t r=pq_assets_find(a,path,e);if(r==MISSING)fatal_asset=path;return r;}

extern volatile uint32_t pq_audio_result;
static uint32_t alloc_linear(uint32_t *out,uint32_t size) {
    register uint32_t a __asm__("r0")=0x10003u;
    register uint32_t b __asm__("r1")=0;
    register uint32_t c __asm__("r2")=0;
    register uint32_t d __asm__("r3")=size;
    register uint32_t e __asm__("r4")=3;
    __asm__ volatile("svc 0x01" : "+r"(a), "+r"(b), "+r"(c), "+r"(d), "+r"(e) : : "r12","lr","cc","memory");
    *out=b;return a;
}
static uint32_t create_event_mode(uint32_t *out,uint32_t mode) {
    register uint32_t a __asm__("r0")=0;
    register uint32_t b __asm__("r1")=mode;
    __asm__ volatile("svc 0x17" : "+r"(a), "+r"(b) : : "r2","r3","r12","lr","cc","memory");
    *out=b;return a;
}
static uint32_t create_event(uint32_t *out){return create_event_mode(out,0);}
static uint32_t map_shared(uint32_t handle) {
    register uint32_t a __asm__("r0")=handle;
    register uint32_t b __asm__("r1")=0x10000000u;
    register uint32_t c __asm__("r2")=3;
    register uint32_t d __asm__("r3")=0x10000000u;
    __asm__ volatile("svc 0x1f" : "+r"(a), "+r"(b), "+r"(c), "+r"(d) : : "r12","lr","cc","memory");
    return a;
}
static uint32_t debug_start(uint32_t srv){
    uint32_t hid=0,r,addr,i;volatile uint32_t *c=ipc();
    r=get_service(srv,"hid:USER",&hid);if(r)return r;
    c[0]=0x000a0000u;r=send(hid);if(r)return r;
    if(!c[3])return 0x5051000au;
    { register uint32_t a __asm__("r0")=c[3];
      register uint32_t b __asm__("r1")=0x10002000u;
      register uint32_t c1 __asm__("r2")=1;
      register uint32_t d __asm__("r3")=0x10000000u;
      __asm__ volatile("svc 0x1f" : "+r"(a),"+r"(b),"+r"(c1),"+r"(d) : : "r12","lr","cc","memory");
      if(a)return a; }
    /* Keep a complete hidden drawing page for each changing screen. */
    r=alloc_linear(&addr,0x100000u);if(r)return r;
    blank_fb=(uint8_t *)(uintptr_t)addr;debug_fb=blank_fb+0x47000u;
    debug_back=debug_fb+0x39000u;top_back=debug_back+0x39000u;
    for(i=0;i<400u*240u*3u;i++)blank_fb[i]=0;
    r=alloc_linear(&addr,0x8e000u);if(r)return r;
    model_pages[0]=(uint8_t *)(uintptr_t)addr;model_pages[1]=model_pages[0]+0x47000u;
    hid_shared=(volatile uint32_t *)0x10002000u;
    return 0;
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
    for(uint32_t i=0;i<0x80000u;i++)top_fb[i]=0;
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
/* ARM11 system tick: 268123480 Hz. Two LCD periods are about 9M ticks.
 * A previous scanout page is not writable until two refresh intervals
 * have elapsed after its replacement. No waiting or drawing while idle. */
static uint64_t display_ticks(void){
    register uint32_t lo __asm__("r0");
    register uint32_t hi __asm__("r1");
    __asm__ volatile("svc 0x28" : "=r"(lo),"=r"(hi) : : "r2","r3","r12","lr","cc","memory");
    return ((uint64_t)hi<<32)|lo;
}
static void display_retire(uint32_t screen){
    if(display_ticks()-last_swap[screen]<9400000u) sleep_ns(35000000u);
}
/* The boot fallback may leave the relay dirty flag set. Retire that
 * descriptor after the synchronous swap so it cannot replay later. */
static void display_clear_pending(volatile uint8_t *header){
    volatile uint32_t *h=(volatile uint32_t *)header;uint32_t old,status,next;
    do { __asm__ volatile("ldrex %0,[%1]" : "=&r"(old) : "r"(h) : "memory");
         next=old&~0xff00u;
         __asm__ volatile("strex %0,%2,[%1]" : "=&r"(status) : "r"(h),"r"(next) : "memory");
    }while(status);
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
          display_clear_pending(h);
        }
      }
    }
    visible_fb[0]=top_fb;visible_fb[1]=bottom_fb;
    last_swap[0]=last_swap[1]=display_ticks();
    c[0]=0x000b0040u;c[1]=0;return send(gsp_handle);
}
/* Runtime debug presentation uses one synchronous GSP buffer swap per
 * completed change. Never queue a second relay swap for the same frame,
 * and never clear/draw into the currently scanned-out page. */
static uint32_t debug_present(uint32_t screen,uint8_t *fb){
    volatile uint32_t *c=ipc();uint32_t r,width=screen?320u:400u;
    if(visible_fb[screen]==fb)return 0;
    c[0]=0x00080082u;c[1]=(uint32_t)(uintptr_t)fb;c[2]=width*240u*3u;c[3]=0;c[4]=0xffff8001u;
    r=send(gsp_handle);if(r){pq_debug_result=r;return r;}
    c[0]=0x00050200u;c[1]=screen;
    c[2]=0;c[3]=(uint32_t)(uintptr_t)fb;c[4]=c[3];c[5]=720;
    c[6]=screen?0x101u:0x141u;c[7]=0;c[8]=0;
    r=send(gsp_handle);if(r){pq_debug_result=r;return r;}
    visible_fb[screen]=fb;last_swap[screen]=display_ticks();
    return 0;
}
static void debug_tick(void){
    uint32_t game=0,changes;
    if(!hid_shared||fatal_asset)return;
    changes=pq_debug_input(&debug_menu,pq_debug_read_pad(hid_shared,debug_menu.previous),&game);
    pq_game_pressed=game;pq_debug_opened=debug_menu.opened;pq_debug_music=debug_menu.music;pq_debug_graphics=debug_menu.graphics;
    if(changes&PQ_DEBUG_PICK_MUSIC){
        uint32_t index=debug_menu.requested[0];
        if(debug_menu.music){pq_audio_result=music_select(index);debug_menu.error=pq_audio_result!=0;}
        else debug_menu.active[0]=index;
    }
    if(changes&PQ_DEBUG_MUSIC){
        if(debug_menu.music){pq_audio_result=music_select(debug_menu.active[0]);debug_menu.error=pq_audio_result!=0;}
        else {pq_audio_result=music_stop();debug_menu.error=pq_audio_result!=0;}
    }
    if(changes&PQ_DEBUG_PICK_GRAPHICS){
        debug_menu.error=graphic_select(debug_menu.requested[1])!=0;
    }
    if(changes&PQ_DEBUG_PICK_MODEL)debug_menu.error=model_select(debug_menu.requested[2])!=0;
    if(fatal_asset)return;
    if(debug_menu.opened&&debug_menu.submenu==3){model_tick();}
    else if(visible_fb[0]==model_pages[0]||visible_fb[0]==model_pages[1]||(changes&PQ_DEBUG_GRAPHICS))debug_present(0,debug_menu.graphics?top_fb:blank_fb);
    if(changes&PQ_DEBUG_REDRAW){
        if(debug_menu.opened){
            uint8_t *old;
            display_retire(1);
            if(debug_menu.submenu)pq_debug_draw_catalog(debug_back,&debug_menu,catalogs[debug_menu.submenu-1]);
            else pq_debug_draw(debug_back,&debug_menu,pq_audio_result==0);
            if(!debug_present(1,debug_back)){old=debug_fb;debug_fb=debug_back;debug_back=old;}
        }else debug_present(1,debug_menu.graphics?bottom_fb:blank_fb);
    }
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
static uint8_t texture_input[2u*1024u*1024u];
static uint8_t texture_rgba[1024u*1024u*4u];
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
        r=required_find(a,paths[j],&e);if(r) return r;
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
/* Narrow native DSP playback path, based on the original component loader
 * 0x45FEB4 and pipe-2/frame handshake at 0x467224. No CSND calls. */
volatile uint32_t pq_audio_result=0xffffffffu;
volatile uint32_t pq_audio_samples=0, pq_audio_rate=0, pq_audio_loop_start=0;
volatile uint32_t pq_dsp_stage=0, pq_dsp_frames=0, pq_dsp_position=0, pq_dsp_sequence=0;
volatile uint32_t pq_dsp_timeouts=0;
static PqAssets music_assets;
static uint32_t asset_file;
static uint8_t dsp_component[0xc288] __attribute__((aligned(16)));
static uint32_t dsp_handle,dsp_irq,dsp_sem,dsp_ready;
static volatile uint8_t *dsp_vars[16][2];
static uint16_t dsp_frame;
static uint32_t pcm_address,pcm_physical,dsp_playing;
#define STREAM_FRAMES 65536u
#define PCM_CAPACITY (2u*STREAM_FRAMES*4u)
static PqAssetEntry stream_entry;
static PqWave stream_wave;
static PqAdx stream_adx;
static PqAdxStream stream_state;
static uint32_t streaming,stream_ids[2],stream_next_id,stream_current,stream_slot;
static uint32_t stream_fill(uint32_t slot,uint32_t *frames){
    volatile uint32_t *c=ipc();uint32_t addr=pcm_address+slot*STREAM_FRAMES*4u,r;
    r=pq_adx_stream_chunk(&music_assets,&stream_entry,&stream_wave,&stream_adx,&stream_state,(int16_t *)(uintptr_t)addr,STREAM_FRAMES,frames);if(r)return r;
    c[0]=0x00130082u;c[1]=addr;c[2]=*frames*4u;c[3]=0;c[4]=0xffff8001u;return send(dsp_handle);
}
static uint32_t dsp_wait(uint32_t ns){
    register uint32_t a __asm__("r0")=dsp_irq;
    register uint32_t b __asm__("r1")=0;
    register uint32_t c __asm__("r2")=ns;
    register uint32_t d __asm__("r3")=0;
    __asm__ volatile("svc 0x24" : "+r"(a),"+r"(b),"+r"(c),"+r"(d) : : "r12","lr","cc","memory");
    if(a)return a;
    a=dsp_irq;
    __asm__ volatile("svc 0x19" : "+r"(a) : : "r1","r2","r3","r12","lr","cc","memory");
    return a;
}
static uint32_t dsp_signal(void){
    register uint32_t a __asm__("r0")=dsp_sem;
    uint32_t zero=0;
    __asm__ volatile("mcr p15,0,%0,c7,c10,4" : : "r"(zero) : "memory");
    __asm__ volatile("svc 0x18" : "+r"(a) : : "r1","r2","r3","r12","lr","cc","memory");
    return a;
}
static uint32_t dsp_set(uint32_t header,uint32_t value){
    volatile uint32_t *c=ipc();c[0]=header;c[1]=value;return send(dsp_handle);
}
static uint32_t dsp_read(void *dst,uint32_t n){
    volatile uint32_t *c=ipc();uint32_t a=c[0x40],b=c[0x41],r;
    /* Retail 0x460270: preserve TLS static-buffer slot across IPC. */
    c[0x40]=(n<<14)|2u;c[0x41]=(uint32_t)(uintptr_t)dst;
    c[0]=0x001000c0u;c[1]=2;c[2]=0;c[3]=n;r=send(dsp_handle);
    c[0x40]=a;c[0x41]=b;
    if(r)return r;return (c[2]&65535u)==n?0:PQ_AUDIO_INVALID;
}
static uint32_t dsp_publish(void){
    uint32_t r;
    *(volatile uint16_t *)dsp_vars[0][dsp_frame&1u]=dsp_frame;
    r=dsp_signal();dsp_frame++;if(!dsp_frame)dsp_frame=2;
    return r;
}
/* Query the kernel mapping before touching DSP-provided addresses. */
static uint32_t dsp_check_mapping(uint32_t addr,uint32_t size){
    register uint32_t a __asm__("r0")=0;
    register uint32_t b __asm__("r1")=0;
    register uint32_t c __asm__("r2")=addr;
    register uint32_t d __asm__("r3");
    register uint32_t e __asm__("r4"),f __asm__("r5");
    if(!pq_dsp_range_ok(addr,size,0x1ff00000u,0x80000u,3))return PQ_AUDIO_INVALID;
    __asm__ volatile("svc 0x02" : "+r"(a),"+r"(b),"+r"(c),"=r"(d),"=r"(e),"=r"(f) : : "r12","lr","cc","memory");
    if(a)return a;
    return pq_dsp_range_ok(addr,size,b,c,d)?0:PQ_AUDIO_INVALID;
}
static uint32_t dsp_init(uint32_t srv){
    volatile uint32_t *c=ipc();uint32_t r,i,j,addr,hello=0;uint16_t count=0,vars[16];
    pq_dsp_stage=1;r=get_service(srv,"dsp::DSP",&dsp_handle);if(r)return r;
    c[0]=0x00120000u;(void)send(dsp_handle);
    pq_dsp_stage=2;
    c[0]=0x001100c2u;c[1]=sizeof(dsp_component);c[2]=0xff;c[3]=0xff;
    c[4]=(sizeof(dsp_component)<<4)|0xau;c[5]=(uint32_t)(uintptr_t)dsp_component;
    r=send(dsp_handle);if(r)return r;if(!(c[2]&255u))return PQ_AUDIO_INVALID;
    pq_dsp_stage=3;r=create_event_mode(&dsp_irq,1);if(r)return r;
    c[0]=0x00150082u;c[1]=2;c[2]=2;c[3]=0;c[4]=dsp_irq;r=send(dsp_handle);if(r)return r;
    c[0]=0x00160000u;r=send(dsp_handle);if(r)return r;dsp_sem=c[3];if(!dsp_sem)return PQ_AUDIO_INVALID;
    r=dsp_set(0x00170040u,0x2000);if(r)return r;
    pq_dsp_stage=4;
    c[0]=0x000d0082u;c[1]=2;c[2]=4;c[3]=(4u<<14)|0x402u;c[4]=(uint32_t)(uintptr_t)&hello;r=send(dsp_handle);if(r)return r;
    r=dsp_set(0x00070040u,0x4000);if(r)return r;
    r=dsp_wait(2000000000u);if(r)return r;
    pq_dsp_stage=5;r=dsp_read(&count,2);if(r)return r;
    if(count<7||count>16)return PQ_AUDIO_INVALID;
    r=dsp_read(vars,2u*count);if(r)return r;
    /* Retail 0x4673B0: map each variable and its bank-1 counterpart. */
    for(i=0;i<count;i++)for(j=0;j<2;j++){
        c[0]=0x000c0040u;c[1]=vars[i]|(j<<16);r=send(dsp_handle);if(r)return r;addr=c[2];
        if(i==0||i==1||i==2||i==4){
            uint32_t size=i==0?2u:i==1?24u*PQ_DSP_SOURCE_SIZE:i==2?PQ_DSP_STATUS_SIZE:44u;
            r=dsp_check_mapping(addr,size);if(r)return r;
        }
        dsp_vars[i][j]=(volatile uint8_t *)(uintptr_t)addr;
    }
    r=dsp_set(0x00070040u,0x4000);if(r)return r;
    dsp_frame=4;r=dsp_publish();if(r)return r;
    pq_dsp_stage=6;return 0;
}
static uint32_t dsp_sync(void){
    uint32_t r=dsp_wait(20000000u);uint16_t counter;volatile uint8_t *status;
    if(r){pq_dsp_timeouts++;return r;}
    counter=*(volatile uint16_t *)dsp_vars[0][(~dsp_frame)&1u];
    if(counter){dsp_frame=(uint16_t)(counter+1u);if(!dsp_frame)dsp_frame=2;}
    status=dsp_vars[2][dsp_frame&1u];
    pq_dsp_position=pq_dsp_rotate(pq_dsp_read32(status+4));
    pq_dsp_sequence=*(volatile uint16_t *)(status+8);
    return 0;
}
static void music_pump(void){
    uint32_t r0=dsp_sync();
    if(r0){pq_audio_result=r0;if(pq_dsp_timeouts>=120u){dsp_ready=0;streaming=0;dsp_playing=0;}return;}
    pq_dsp_timeouts=0;
    if(streaming&&pq_dsp_sequence==stream_ids[stream_current^1u]){
        uint32_t retired=stream_current,frames,r;volatile uint8_t *source=dsp_vars[1][dsp_frame&1u];
        stream_current^=1u;
        r=stream_fill(retired,&frames);
        if(r){pq_audio_result=r;streaming=0;*(volatile uint16_t *)(source+160)=0;pq_dsp_write32(source,0x30010000u);dsp_playing=0;}
        else {stream_next_id=(stream_next_id%65535u)+1u;stream_ids[retired]=stream_next_id;
            *(volatile uint16_t *)(source+74)=0;pq_dsp_write32(source,0);
            pq_dsp_queue(source,stream_slot,pcm_physical+retired*STREAM_FRAMES*4u,frames,stream_next_id);stream_slot=(stream_slot+1u)&3u;}
    }
    if(dsp_publish()){dsp_ready=0;return;}
    pq_dsp_frames++;
}
/* Disable and clear queued buffers before reusing PCM. */
static uint32_t music_stop(void){
    uint32_t r;volatile uint8_t *source;
    if(!dsp_ready||!dsp_playing)return 0;
    r=dsp_sync();if(r)return r;
    source=dsp_vars[1][dsp_frame&1u];
    *(volatile uint16_t *)(source+160)=0;
    *(volatile uint16_t *)(source+162)=1;
    pq_dsp_write32(source,0x30010000u);
    r=dsp_publish();if(r)return r;
    r=dsp_sync();if(r)return r;
    pq_dsp_enable(dsp_vars[1][dsp_frame&1u],0);
    r=dsp_publish();if(r)return r;
    r=dsp_sync();if(r)return r;
    dsp_playing=0;streaming=0;
    return dsp_publish();
}
static uint32_t music_select(uint32_t index){
    const PqAssets *assets=&music_assets;PqAssetEntry entry;PqWave wave;PqAdx adx;
    uint32_t r,i,frames0=0,frames1=0;volatile uint8_t *source;
    if(index>=debug_menu.count[0])return PQ_AUDIO_INVALID;
    if(!dsp_ready){r=music_start(service_manager,assets);if(r)return r;}
    r=required_find(assets,catalogs[0][index].path,&entry);if(r)return r;
    if(catalogs[0][index].index==PQ_DEBUG_NONE){wave.offset=0;wave.size=entry.size;}
    else {r=pq_awb_find(assets,&entry,catalogs[0][index].index,&wave);if(r)return r;}
    r=pq_adx_open(assets,&entry,&wave,&adx);if(r)return r;
    r=music_stop();if(r)return r;
    streaming=0;
    stream_entry=entry;stream_wave=wave;stream_adx=adx;pq_adx_stream_init(&stream_state,&stream_adx);
    r=stream_fill(0,&frames0);if(r)return r;r=stream_fill(1,&frames1);if(r)return r;
    if(!frames0||!frames1)return PQ_AUDIO_INVALID;
    r=dsp_sync();if(r)return r;
    pq_dsp_stage=7;
    pq_dsp_master(dsp_vars[4][dsp_frame&1u]);
    source=dsp_vars[1][dsp_frame&1u];
    for(i=1;i<24;i++){
        volatile uint8_t *p=source+i*PQ_DSP_SOURCE_SIZE;
        *(volatile uint16_t *)(p+160)=0;*(volatile uint16_t *)(p+162)=1;
        pq_dsp_write32(p,0x30010000u);
    }
    pq_dsp_source(source,pcm_physical,frames0,0,0);
    pq_dsp_queue(source,0,pcm_physical+STREAM_FRAMES*4u,frames1,2);
    stream_ids[0]=1;stream_ids[1]=2;stream_next_id=2;stream_current=0;stream_slot=1;streaming=1;
    r=dsp_publish();if(r)return r;
    debug_menu.active[0]=index;dsp_playing=1;
    pq_audio_samples=adx.samples;pq_audio_rate=adx.rate;pq_audio_loop_start=adx.loop_start;
    pq_dsp_stage=8;return 0;
}
static uint32_t catalog_load(const PqAssets *assets,uint32_t kind,const char *path){
    PqAssetEntry e;uint32_t r,i,j,n;
    r=required_find(assets,path,&e);if(r)return r;
    if(e.size%sizeof(PqDebugEntry)||e.size>sizeof(catalogs[kind]))return PQ_AUDIO_INVALID;
    r=pq_assets_read(assets,&e,0,catalogs[kind],e.size);if(r)return r;
    n=e.size/sizeof(PqDebugEntry);
    for(i=0;i<n;i++){
        PqDebugEntry *v=&catalogs[kind][i];
        v->label[sizeof(v->label)-1]=0;v->path[sizeof(v->path)-1]=0;
        if(!kind&&v->index==1u){const char *t="BGM_001";for(j=0;t[j]&&t[j]==v->label[j];j++){}if(!t[j]&&!v->label[j])debug_menu.active[0]=i;}
        if(kind==1&&v->index==0u){const char *t="title/fiction.ctpk";for(j=0;t[j]&&t[j]==v->path[j];j++){}if(!t[j]&&!v->path[j])debug_menu.active[1]=i;}
    }
    debug_menu.count[kind]=n;
    if(kind!=2&&debug_menu.active[kind]==PQ_DEBUG_NONE&&n)debug_menu.active[kind]=0;
    if(n&&debug_menu.active[kind]!=PQ_DEBUG_NONE)debug_menu.cursor[kind]=debug_menu.active[kind];
    return 0;
}
static uint32_t graphic_select(uint32_t index){
    PqAssetEntry e;PqTextureInfo info;uint32_t r,i,draw_w,draw_h;
    const PqDebugEntry *v;const char *fiction="title/fiction.ctpk";
    if(index>=debug_menu.count[1])return PQ_TEX_INVALID;
    v=&catalogs[1][index];r=required_find(&music_assets,v->path,&e);if(r)return r;
    if(e.size>sizeof(texture_input))return PQ_TEX_CAPACITY;
    r=pq_assets_read(&music_assets,&e,0,texture_input,e.size);if(r)return r;
    r=(uint32_t)pq_texture_info(texture_input,e.size,v->index,&info);if(r)return r;
    r=(uint32_t)pq_texture_decode(texture_input,e.size,v->index,texture_rgba,sizeof(texture_rgba));if(r)return r;
    display_retire(0);
    for(i=0;fiction[i]&&fiction[i]==v->path[i];i++){}
    if(!fiction[i]&&!v->path[i]&&v->index==0&&info.width==512&&info.height==256)
        pq_display_native_region(top_back,400u,texture_rgba,info.width,info.height,0u,8u,0u);
    else {
        draw_w=info.width;draw_h=info.height;
        while(draw_w>400u||draw_h>240u){draw_w=(draw_w+1u)/2u;draw_h=(draw_h+1u)/2u;}
        pq_display_compose(top_back,400u,texture_rgba,info.width,info.height,draw_w,draw_h,0u);
    }
    if(debug_menu.graphics){r=debug_present(0,top_back);if(r)return r;}
    {uint8_t *old=top_fb;top_fb=top_back;top_back=old;}
    debug_menu.active[1]=index;return 0;
}
static uint32_t model_select(uint32_t index){
    PqAssetEntry e;uint32_t r;const PqDebugEntry *v;
    if(index>=debug_menu.count[2])return PQ_TEX_INVALID;
    v=&catalogs[2][index];r=required_find(&music_assets,v->path,&e);if(r)return r;
    if(e.size>sizeof(texture_input))return PQ_TEX_CAPACITY;
    r=pq_assets_read(&music_assets,&e,0,texture_input,e.size);if(r)return r;
    view_model_free(&model);debug_menu.active[2]=PQ_DEBUG_NONE;
    if(!view_model_open((ViewFile){texture_input,e.size},v->index,&model))return PQ_TEX_INVALID;
    camera=(ViewCamera){0,0,0,0};debug_menu.active[2]=index;model_dirty=1;return 0;
}
/* User-facing orbit preview, not a claim of original shader or skeletal execution.
 * Render at 200x120 and present through the existing protected LCD page swap. */
static void model_tick(void){
    uint32_t pos,x,y,c;int32_t dx,dy;uint8_t *page;uint64_t now=display_ticks();
    if(!model.nv||!model_pages[0])return;
    if(now-model_last<22000000u && !model_dirty)return;
    pos=pq_debug_read_circle(hid_shared);dx=(int16_t)pos;dy=(int16_t)(pos>>16);
    if(dx>18||dx< -18){camera.yaw+=(float)dx*0.0015f;model_dirty=1;}
    if(dy>18||dy< -18){camera.pitch+=(float)dy*0.0015f;if(camera.pitch>1.5f)camera.pitch=1.5f;if(camera.pitch< -1.5f)camera.pitch=-1.5f;model_dirty=1;}
    if(camera.yaw>6.2831853f)camera.yaw-=6.2831853f;if(camera.yaw< -6.2831853f)camera.yaw+=6.2831853f;
    if(!model_dirty && (visible_fb[0]==model_pages[0]||visible_fb[0]==model_pages[1]))return;
    if(!view_model_render_camera(&model,model_pixels,200,120,camera,1)){debug_menu.error=1;return;}
    display_retire(0);page=visible_fb[0]==model_pages[0]?model_pages[1]:model_pages[0];
    for(x=0;x<400;x++)for(y=0;y<240;y++){uint8_t *d=page+3u*(x*240u+239u-y);c=model_pixels[(y/2u)*200u+x/2u];d[0]=(uint8_t)c;d[1]=(uint8_t)(c>>8);d[2]=(uint8_t)(c>>16);}
    if(!debug_present(0,page))model_dirty=0;model_last=display_ticks();
}
static uint32_t music_start(uint32_t srv,const PqAssets *assets){
    PqAssetEntry entry;uint32_t r;
    if(dsp_ready)return 0;
    r=required_find(assets,"sound/dsp_component.bin",&entry);if(r)return r;
    if(entry.size!=sizeof(dsp_component))return PQ_AUDIO_INVALID;
    r=pq_assets_read(assets,&entry,0,dsp_component,sizeof(dsp_component));if(r)return r;
    /* Fixed half-MiB pool, independent of track duration or catalogue. */
    r=alloc_linear(&pcm_address,PCM_CAPACITY);if(r)return r;
    if(pcm_address>=0x14000000u&&pcm_address<=0x1c000000u-PCM_CAPACITY)pcm_physical=pcm_address+0x0c000000u;
    else if(pcm_address>=0x30000000u&&pcm_address<=0x40000000u-PCM_CAPACITY)pcm_physical=pcm_address-0x10000000u;
    else return PQ_AUDIO_INVALID;
    r=dsp_init(srv);if(r)return r;
    dsp_ready=1;
    return 0;
}
static void assets_close(void) {
    volatile uint32_t *c=ipc();if(!asset_file)return;
    c[0]=0x08080000u;(void)send(asset_file);
    { register uint32_t h __asm__("r0")=asset_file;
      __asm__ volatile("svc 0x23" : "+r"(h) : : "r1","r2","r3","r12","lr","cc","memory"); }
    asset_file=0;
}
static uint32_t assets_smoke(uint32_t srv) {
    char path[1040]; char marker[4]; static const char empty[]=""; static const uint32_t self_path[3]={0,0,0};
    uint32_t fs=0,r,n=0,size,base,length; uint32_t internal=!pq_service_list && !pq_arglist && !pq_runflags; volatile uint32_t *c=ipc();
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
    r=send(fs); if(r) {fatal_asset=internal?"RomFS/data.cpk":"pq_boot.assets";return r;} asset_file=c[3];
    c[0]=0x08040000u; r=send(asset_file); size=c[2];
    if(!r && c[3]) r=0x50510005u;
    if(!r && internal) { r=pq_romfs_cpk(&asset_file,sd_read,size,&base,&length); if(!r) r=pq_cpk_open(&a,&asset_file,sd_read,length,base); }
    else if(!r) r=pq_assets_open(&a,&asset_file,sd_read,size);
    if(!r) { pq_assets_count=a.count; r=required_find(&a,"boot.bin",&e); }
    if(!r && e.size!=sizeof(marker)) r=0x50510006u;
    if(!r) r=pq_assets_read(&a,&e,0,marker,sizeof(marker));
    if(!r && (marker[0]!='P'||marker[1]!='Q'||marker[2]!='O'||marker[3]!='K')) r=0x50510007u;
    if(!r) { lightweight=pq_assets_find(&a,"debug/lightweight.bin",&e)==0;
        if(!lightweight){pq_texture_result=texture_smoke(&a);if(top_fb&&bottom_fb)r=display_assets(&a);}
    }
    if(!r){music_assets=a;r=catalog_load(&a,0,"debug/music.lst");if(!r)r=catalog_load(&a,1,"debug/graphics.lst");if(!r)r=catalog_load(&a,2,"debug/models.lst");}
    return r;
}
void pq_main(void) {
    uint32_t srv=0;
    pq_smoke_result=runtime_smoke()?0x50515331u:0xBAD00001u;
    pq_debug_init(&debug_menu);
    (void)srv_start(&srv);service_manager=srv;
    pq_graphics_result=display_start(srv);
    pq_assets_result=assets_smoke(srv);
    if(!pq_graphics_result) {
        if(fatal_asset){pq_debug_draw_missing(bottom_fb,fatal_asset);fatal_shown=1;}
        else if(pq_assets_result) {
            pq_display_error(top_fb,400,pq_assets_result);
            pq_display_error(bottom_fb,320,pq_assets_result);
        }
        pq_graphics_result=display_show();
    }
    if(!pq_graphics_result)pq_debug_result=debug_start(srv);
    if(!pq_assets_result&&!lightweight&&debug_menu.count[0]) pq_audio_result=music_select(debug_menu.active[0]);
    if(pq_assets_result)assets_close();
    for (;;) {
        if(fatal_asset){
            if(!fatal_shown&&debug_back){(void)music_stop();display_retire(1);pq_debug_draw_missing(debug_back,fatal_asset);if(!debug_present(1,debug_back))fatal_shown=1;}
            sleep_thread();continue;
        }
        debug_tick();
        if(dsp_ready) music_pump(); else sleep_ns(16666667u);
        if(gsp_shared) drain_relay();
    }
}
