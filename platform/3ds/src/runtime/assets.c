#include "pq_assets.h"
#define BAD 0x50510001u
#define MISSING 0x50510002u
static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
uint32_t pq_assets_open(PqAssets *a, void *ctx, PqAssetRead read, uint32_t size) {
    unsigned char h[16]; uint32_t i, r, count;
    static const char magic[]="PQASSET1";
    a->count=0; a->format=0; a->base=0;
    if(size<16) return BAD;
    r=read(ctx,0,h,16); if(r) return r;
    for(i=0;i<8;i++) if(h[i]!=(unsigned char)magic[i]) return BAD;
    count=le32(h+8);
    if(le32(h+12)!=size || count>(size-16)/PQ_ASSET_RECORD) return BAD;
    a->ctx=ctx; a->read=read; a->size=size; a->count=count; return 0;
}
uint32_t pq_assets_find(const PqAssets *a, const char *name, PqAssetEntry *entry) {
    if(a->format) return pq_cpk_find(a,name,entry);
    unsigned char b[PQ_ASSET_RECORD]; uint32_t i,j,r,off,size;
    for(i=0;i<a->count;i++) {
        r=a->read(a->ctx,16+i*PQ_ASSET_RECORD,b,sizeof(b)); if(r) return r;
        for(j=0;j<PQ_ASSET_NAME && b[j] && b[j]==(unsigned char)name[j];j++) {}
        if(j==PQ_ASSET_NAME || b[j] || name[j]) continue;
        off=le32(b+120); size=le32(b+124);
        if(off<16+a->count*PQ_ASSET_RECORD || off>a->size || size>a->size-off) return BAD;
        entry->offset=off; entry->size=size; entry->stored_size=size; return 0;
    }
    return MISSING;
}
uint32_t pq_assets_read(const PqAssets *a, const PqAssetEntry *e, uint32_t offset, void *dst, uint32_t bytes) {
    if(a->format) return pq_cpk_read(a,e,offset,dst,bytes);
    if(e->offset>a->size || e->size>a->size-e->offset || offset>e->size || bytes>e->size-offset) return BAD;
    if(!bytes) return 0;
    return a->read(a->ctx,e->offset+offset,dst,bytes);
}
uint32_t pq_assets_path(char *out, uint32_t cap, const char *arg) {
    const char *p=arg; uint32_t len=0,slash=0,i; static const char file[]="pq_boot.assets";
    static const char fallback[]="/3ds/pq_boot/";
    if(p && p[0]=='s' && p[1]=='d' && p[2]=='m' && p[3]=='c' && p[4]==':') p+=5;
    if(p && p[0]=='/') {
        while(len<1024 && p[len]) { if(p[len]=='/') slash=len+1; len++; }
        if(len==1024 || !slash || slash==len) return BAD;
    } else { p=fallback; slash=sizeof(fallback)-1; }
    if(slash+sizeof(file)>cap) return BAD;
    for(i=0;i<slash;i++) out[i]=p[i];
    for(i=0;i<sizeof(file);i++) out[slash+i]=file[i];
    return 0;
}
