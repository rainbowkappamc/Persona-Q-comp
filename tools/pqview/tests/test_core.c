#include "pqview_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static ViewFile readfile(const char *p){FILE *f=fopen(p,"rb");long n;uint8_t *b;assert(f);assert(!fseek(f,0,SEEK_END));n=ftell(f);assert(n>0&&n<0x10000000);rewind(f);b=malloc((size_t)n);assert(b&&fread(b,1,(size_t)n,f)==(size_t)n);fclose(f);return (ViewFile){b,(uint32_t)n};}
int main(int argc,char **argv){ViewFile f,ref;PqTextureInfo t;PqAdx a;uint8_t *rgba;int16_t *pcm;FILE *out;uint32_t n;assert(argc==5);f=readfile(argv[1]);assert(!view_texture(f,0,&t,NULL,0));assert(t.width==256&&t.height==128&&t.format==12);rgba=malloc(t.width*t.height*4);assert(rgba&&!view_texture(f,0,&t,rgba,t.width*t.height*4));assert(view_texture(f,0,&t,rgba,1));assert(view_texture(f,1,&t,NULL,0));out=fopen(argv[4],"wb");assert(out&&fwrite(rgba,1,256*128*4,out)==256*128*4);fclose(out);free(rgba);free((void*)f.data);f=readfile(argv[2]);assert(!view_adx(f,&a,NULL,0));n=a.samples*a.channels;pcm=malloc((size_t)n*2);assert(pcm&&!view_adx(f,&a,pcm,n));assert(view_adx(f,&a,pcm,1));ref=readfile(argv[3]);assert(ref.size>=n*2&&ref.size-n*2<32*a.channels*2&&!memcmp(ref.data,pcm,n*2));printf("CTPK: 256x128 ETC1; ADX: %u Hz, %u channels, %u frames, loop %u..%u; PCM byte-identical to reference.\n",a.rate,a.channels,a.samples,a.loop_start,a.loop_end);free((void*)ref.data);free(pcm);free((void*)f.data);return 0;}
