#include "pq_audio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t rd(void *ctx,uint32_t off,void *dst,uint32_t n){FILE *f=ctx;return fseek(f,(long)off,SEEK_SET)||fread(dst,1,n,f)!=n;}
int main(int argc,char **argv){
 PqAssets a;PqAssetEntry e;PqWave w;PqAdx d;FILE *f,*out;long size;uint32_t base,len;int16_t *pcm;
 assert(argc==4);f=fopen(argv[1],"rb");assert(f);assert(!fseek(f,0,SEEK_END));size=ftell(f);assert(size>0);
 if(!strcmp(argv[2],"romfs")){assert(!pq_romfs_cpk(f,rd,(uint32_t)size,&base,&len));assert(!pq_cpk_open(&a,f,rd,len,base));}
 else assert(!pq_assets_open(&a,f,rd,(uint32_t)size));
 assert(!pq_assets_find(&a,"sound/bgm/sys_stream_streamfiles.awb",&e));assert(pq_awb_find(&a,&e,2,&w));assert(!pq_awb_find(&a,&e,1,&w));assert(!pq_adx_open(&a,&e,&w,&d));
 printf("BGM_001: %u Hz, %u channels, %u frames, loop %u..%u\n",d.rate,d.channels,d.samples,d.loop_start,d.loop_end);
 assert(d.rate==32728&&d.channels==2&&d.samples==3049740&&d.loop_start==831936&&d.loop_end==3049740);
 pcm=malloc(d.samples*d.channels*sizeof(*pcm));assert(pcm);assert(pq_adx_decode(&a,&e,&w,&d,pcm,1));assert(!pq_adx_decode_stereo(&a,&e,&w,&d,pcm,d.samples*d.channels));
 out=fopen(argv[3],"wb");assert(out);assert(fwrite(pcm,sizeof(*pcm),d.samples*d.channels,out)==d.samples*d.channels);fclose(out);free(pcm);fclose(f);puts("Audio decoder PASS");return 0;
}
