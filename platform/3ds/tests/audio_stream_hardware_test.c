#include "pq_audio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t rd(void *ctx,uint32_t off,void *dst,uint32_t n){FILE *f=ctx;return fseek(f,(long)off,SEEK_SET)||fread(dst,1,n,f)!=n;}
#define CHUNK 65536u
static void check(PqAssets *a,PqAssetEntry *e,PqWave *w){
 PqAdx d;PqAdxStream s;uint32_t n,i,offset=0,total=0,end,loop;
 assert(!pq_adx_open(a,e,w,&d));end=d.loop_end?d.loop_end:d.samples;loop=d.loop_end?d.loop_start:0;
 int16_t *reference=malloc((size_t)d.samples*d.channels*2),*pcm=malloc(CHUNK*4);assert(reference&&pcm);
 assert(!pq_adx_decode_stereo(a,e,w,&d,reference,d.samples*d.channels));pq_adx_stream_init(&s,&d);
 while(total<end+CHUNK*2){assert(!pq_adx_stream_chunk(a,e,w,&d,&s,pcm,CHUNK,&n));assert(n&&n<=CHUNK);
  if(offset==end)offset=loop;
  assert(n<=end-offset);
  for(i=0;i<n;i++){assert(pcm[2*i]==reference[(offset+i)*d.channels]);assert(pcm[2*i+1]==reference[(offset+i)*d.channels+d.channels-1]);}
  offset+=n;total+=n;
 }
 printf("Streaming parity: %u Hz, %u channels, %u samples checked incl. loop, %u frame chunks\n",d.rate,d.channels,total,CHUNK);free(reference);free(pcm);
}
int main(int argc,char **argv){
 PqAssets a;PqAssetEntry e;PqWave w;uint32_t base,len,id;FILE *f;long size;
 assert(argc==3);f=fopen(argv[1],"rb");assert(f);assert(!fseek(f,0,SEEK_END));size=ftell(f);assert(size>0);
 assert(!pq_romfs_cpk(f,rd,(uint32_t)size,&base,&len));assert(!pq_cpk_open(&a,f,rd,len,base));assert(!pq_assets_find(&a,"sound/bgm/sys_stream_streamfiles.awb",&e));assert(!pq_awb_find(&a,&e,1,&w));check(&a,&e,&w);
 /* Also exercise an original mono ADX. */
 for(id=0;id<475;id++){PqAdx d;if(!pq_awb_find(&a,&e,id,&w)&&!pq_adx_open(&a,&e,&w,&d)&&d.channels==1){check(&a,&e,&w);break;}}assert(id<475);fclose(f);
 f=fopen(argv[2],"rb");assert(f);assert(!fseek(f,0,SEEK_END));size=ftell(f);assert(size>0);memset(&a,0,sizeof(a));memset(&e,0,sizeof(e));a.ctx=f;a.read=rd;a.size=(uint32_t)size;e.size=e.stored_size=w.size=(uint32_t)size;w.offset=0;check(&a,&e,&w);fclose(f);return 0;
}
