/* Host integration test: exercise every generated catalogue item from CIA or 3DSX assets. */
#include "pq_assets.h"
#include "pq_audio.h"
#include "pq_debug.h"
#include "pq_texture.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {FILE *f;uint32_t base,size;} Reader;
static uint32_t rd(void *ctx,uint32_t off,void *dst,uint32_t n){Reader *r=ctx;return off>r->size||n>r->size-off||fseek(r->f,(long)r->base+off,SEEK_SET)||fread(dst,1,n,r->f)!=n;}
static uint32_t le32(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t al(uint32_t x){return (x+63u)&~63u;}
static uint32_t hash(uint32_t h,const void *p,size_t n){const uint8_t *b=p;while(n--)h=(h^*b++)*16777619u;return h;}
static uint8_t input[2*1024*1024],rgba[1024*1024*4];static PqDebugEntry list[PQ_DEBUG_MAX_ENTRIES];static int16_t chunk[262144*2];
int main(int argc,char **argv){
 Reader r;PqAssets a;PqAssetEntry e,v;PqWave w;PqAdx d;PqAdxStream stream;PqTextureInfo info;uint32_t base,len,k,n,i,j,got,err,fail=0,counts[2]={0,0},h[2]={2166136261u,2166136261u};uint8_t hdr[512];int16_t *full;
 assert(argc==3);r.f=fopen(argv[1],"rb");assert(r.f);fseek(r.f,0,SEEK_END);r.size=ftell(r.f);r.base=0;
 if(!strcmp(argv[2],"cia")){assert(!rd(&r,0,hdr,512));base=al(al(al(le32(hdr))+le32(hdr+8))+le32(hdr+12));base=al(base+le32(hdr+16));assert(!rd(&r,base,hdr,512));assert(!memcmp(hdr+0x100,"NCCH",4));r.base=base+512u*le32(hdr+0x1b0);r.size=512u*le32(hdr+0x1b4);assert(!pq_romfs_cpk(&r,rd,r.size,&base,&len));assert(!pq_cpk_open(&a,&r,rd,len,base));}
 else assert(!pq_assets_open(&a,&r,rd,r.size));
 for(k=0;k<2;k++){
  assert(!pq_assets_find(&a,k?"debug/graphics.lst":"debug/music.lst",&e));assert(e.size<=sizeof(list)&&!(e.size%sizeof(*list)));n=e.size/sizeof(*list);assert(!pq_assets_read(&a,&e,0,list,e.size));
  for(i=0;i<n;i++){
   if(pq_assets_find(&a,list[i].path,&v)){printf("MISSING %s\n",list[i].path);fail++;continue;}
   if(k){err=v.size>sizeof(input)?PQ_TEX_CAPACITY:pq_assets_read(&a,&v,0,input,v.size);if(!err)err=pq_texture_info(input,v.size,list[i].index,&info);if(!err)err=pq_texture_decode(input,v.size,list[i].index,rgba,sizeof(rgba));if(err){printf("GRAPHIC %s %u error %u\n",list[i].path,list[i].index,err);fail++;continue;}h[k]=hash(h[k],input,v.size);h[k]=hash(h[k],rgba,info.width*info.height*4u);}
   else {
    if(list[i].index==PQ_DEBUG_NONE){w.offset=0;w.size=v.size;}else assert(!pq_awb_find(&a,&v,list[i].index,&w));
    assert(!pq_adx_open(&a,&v,&w,&d));full=malloc((size_t)d.samples*d.channels*2);assert(full);assert(!pq_adx_decode_stereo(&a,&v,&w,&d,full,d.samples*d.channels));
    pq_adx_stream_init(&stream,&d);uint32_t pos=0,end=d.loop_end?d.loop_end:d.samples;
    do {assert(!pq_adx_stream_chunk(&a,&v,&w,&d,&stream,chunk,262144,&got));assert(got&&got<=262144&&got<=end-pos);for(j=0;j<got;j++){assert(chunk[2*j]==full[(pos+j)*d.channels]);assert(chunk[2*j+1]==full[(pos+j)*d.channels+d.channels-1]);}h[k]=hash(h[k],chunk,got*4u);pos+=got;}while(pos<end);
    assert(!pq_adx_stream_chunk(&a,&v,&w,&d,&stream,chunk,262144,&got));pos=d.loop_end?d.loop_start:0;for(j=0;j<got;j++){assert(chunk[2*j]==full[(pos+j)*d.channels]);assert(chunk[2*j+1]==full[(pos+j)*d.channels+d.channels-1]);}free(full);
   }
   counts[k]++;
  }
  printf("%s: %u/%u decoded, hash %08x\n",k?"CTPK":"ADX",counts[k],n,h[k]);fflush(stdout);
 }
 fclose(r.f);printf("Catalogue integration: %s\n",fail?"FAIL":"PASS");return fail!=0;
}
