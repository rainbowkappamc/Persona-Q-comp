/* Optional host-only scan: original, unmodified AFS2 bank at an offset in a CCI. */
#include "pq_audio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
struct Reader{FILE *f;long base;};
static uint32_t rd(void *ctx,uint32_t off,void *dst,uint32_t n){struct Reader *r=ctx;return fseek(r->f,r->base+(long)off,SEEK_SET)||fread(dst,1,n,r->f)!=n;}
int main(int argc,char **argv){
 struct Reader r;PqAssets a;PqAssetEntry e;PqWave w;PqAdx d;uint32_t size,i,adx=0,hca=0,fail=0,mono=0,stereo=0;uint8_t h[4];int16_t *pcm=malloc(32000000u*sizeof(*pcm));assert(pcm);
 assert(argc==4);r.f=fopen(argv[1],"rb");assert(r.f);r.base=strtol(argv[2],0,0);size=(uint32_t)strtoul(argv[3],0,0);
 memset(&a,0,sizeof(a));a.ctx=&r;a.read=rd;a.size=size;a.format=0;e.offset=0;e.size=e.stored_size=size;
 for(i=0;i<475;i++){
  if(pq_awb_find(&a,&e,i,&w)||pq_assets_read(&a,&e,w.offset,h,4)){fail++;continue;}
  if(!memcmp(h,"HCA",3)){hca++;continue;}
  if(pq_adx_open(&a,&e,&w,&d)||pq_adx_decode(&a,&e,&w,&d,pcm,32000000u)){printf("ADX fail id=%u\n",i);fail++;continue;}
  adx++;if(d.channels==1)mono++;else stereo++;
 }
 printf("ADX decoded: %u (mono %u stereo %u); HCA identified: %u; failures: %u\n",adx,mono,stereo,hca,fail);free(pcm);fclose(r.f);return fail!=0;
}
