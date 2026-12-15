#include "pq_assets.h"
#include "pq_audio.h"
#include "pq_debug.h"
#include "pq_texture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { FILE *f; unsigned ipc; } Reader;
static uint32_t rd(void *ctx,uint32_t off,void *dst,uint32_t n){Reader *r=ctx;r->ipc+=(n+65535u)/65536u;return fseek(r->f,off,SEEK_SET)||fread(dst,1,n,r->f)!=n;}
static uint32_t hash(uint32_t h,const void *p,size_t n){const unsigned char *b=p;while(n--)h=(h^*b++)*16777619u;return h;}
static PqDebugEntry list[PQ_DEBUG_MAX_ENTRIES];static uint8_t input[2*1024*1024],rgba[4*1024*1024];static PqAdxStream s;static int16_t pcm[65536*2];
int main(int argc,char **argv){
 Reader r={0};PqAssets a;PqAssetEntry e,v;PqWave w;PqAdx d;PqTextureInfo info;uint32_t size,base,len,n,i,j,h=2166136261u,got;assert(argc==3);
 r.f=fopen(argv[1],"rb");assert(r.f);assert(!fseek(r.f,0,SEEK_END));size=ftell(r.f);
 if(!strcmp(argv[2],"romfs")){assert(!pq_romfs_cpk(&r,rd,size,&base,&len));assert(!pq_cpk_open(&a,&r,rd,len,base));}else assert(!pq_assets_open(&a,&r,rd,size));
 r.ipc=0;assert(!pq_assets_find(&a,"debug/graphics.lst",&e));printf("cold graphic list lookup: %u IPC reads\n",r.ipc);assert(!pq_assets_read(&a,&e,0,list,e.size));n=e.size/sizeof(*list);
 r.ipc=0;for(i=0;i<n;i++){assert(!pq_assets_find(&a,list[i].path,&v));h=hash(h,&v,sizeof(v));}printf("all %u graphic lookups: %u IPC reads, hash %08x\n",n,r.ipc,h);
 r.ipc=0;h=2166136261u;for(i=0;i<n;i++){assert(!pq_assets_find(&a,list[i].path,&v));assert(v.size<=sizeof(input));assert(!pq_assets_read(&a,&v,0,input,v.size));assert(!pq_texture_info(input,v.size,list[i].index,&info));assert(!pq_texture_decode(input,v.size,list[i].index,rgba,sizeof(rgba)));h=hash(h,rgba,info.width*info.height*4u);}printf("all graphics decode: %u IPC reads, hash %08x\n",r.ipc,h);
 assert(!pq_assets_find(&a,"debug/music.lst",&e));assert(!pq_assets_read(&a,&e,0,list,e.size));n=e.size/sizeof(*list);r.ipc=0;h=2166136261u;
 for(i=0;i<n;i++){assert(!pq_assets_find(&a,list[i].path,&v));if(list[i].index==PQ_DEBUG_NONE){w.offset=0;w.size=v.size;}else assert(!pq_awb_find(&a,&v,list[i].index,&w));assert(!pq_adx_open(&a,&v,&w,&d));h=hash(h,&w,sizeof(w));h=hash(h,&d,sizeof(d));pq_adx_stream_init(&s,&d);for(j=0;j<2;j++){assert(!pq_adx_stream_chunk(&a,&v,&w,&d,&s,pcm,65536,&got));h=hash(h,pcm,got*4u);}}
 printf("all %u music lookups + first two chunks: %u IPC reads, hash %08x\n",n,r.ipc,h);fclose(r.f);return 0;
}
