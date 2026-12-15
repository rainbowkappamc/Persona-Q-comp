#include "pq_assets.h"
#include "pq_texture.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
static uint32_t rd(void *ctx,uint32_t off,void *dst,uint32_t n){FILE *f=ctx;return fseek(f,(long)off,SEEK_SET)||fread(dst,1,n,f)!=n;}
static uint8_t input[65792],reference[65792],rgba[512*256*4];
int main(int argc,char **argv){
 static const char *paths[]={"boot.bin","battle/panel/bokosuka/cutin_001.ctpk","title/fiction.ctpk","battle/panel/bustup/btl_face_001.ctpk","effect/be_0001.stex","font/f09_001.tmx"};
 PqAssets a;PqAssetEntry e;PqTextureInfo t;FILE *f,*ref;long size;uint32_t base,len,i;char path[256];
 assert(argc==3);f=fopen(argv[1],"rb");assert(f);assert(!fseek(f,0,SEEK_END));size=ftell(f);assert(size>0);
 assert(!pq_romfs_cpk(f,rd,(uint32_t)size,&base,&len));assert(!pq_cpk_open(&a,f,rd,len,base));assert(a.count==6);
 for(i=0;i<6;i++){assert(!pq_assets_find(&a,paths[i],&e));assert(e.size<=sizeof(input));assert(!pq_assets_read(&a,&e,0,input,e.size));snprintf(path,sizeof(path),"%s/%s",argv[2],paths[i]);ref=fopen(path,"rb");assert(ref);assert(fread(reference,1,sizeof(reference),ref)==e.size);fclose(ref);assert(!memcmp(input,reference,e.size));if(i){assert(e.stored_size<e.size);assert(!pq_texture_info(input,e.size,0,&t));assert(!pq_texture_decode(input,e.size,0,rgba,sizeof(rgba)));}printf("%s: %u -> %u, exact bytes\n",paths[i],e.stored_size,e.size);}
 assert(pq_assets_find(&a,"not_found",&e));fclose(f);puts("RomFS / CPK / original CRILAYLA / texture: PASS");return 0;}
