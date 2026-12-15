#include "pq_texture.h"
#include "pq_assets.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t read_file(void *ctx,uint32_t off,void *dst,uint32_t n){FILE *f=ctx;return fseek(f,(long)off,SEEK_SET)||fread(dst,1,n,f)!=n;}
static uint32_t hash(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
int main(int argc,char **argv){
 static const char *paths[]={"battle/panel/bustup/btl_face_001.ctpk","effect/be_0001.stex","font/f09_001.tmx"};
 static const uint32_t w[]={256,64,256},h[]={128,64,256},format[]={13,13,0x114},expected[]={0x2819b77c,0xa175ddbe,0x875590a7};
 static uint8_t in[33024],out[262144];uint8_t pal[1024],tga[30]={0},etc[32+32+32]={0};PqAssets a;PqAssetEntry e;PqTextureInfo i;PqTextureFormat f;uint32_t j,k;FILE *fp;long size;
 assert(argc==2);fp=fopen(argv[1],"rb");assert(fp);assert(!fseek(fp,0,SEEK_END));size=ftell(fp);assert(size>0);assert(!pq_assets_open(&a,fp,read_file,(uint32_t)size));
 for(j=0;j<3;j++){assert(!pq_assets_find(&a,paths[j],&e));assert(e.size<=sizeof(in));assert(!pq_assets_read(&a,&e,0,in,e.size));assert(!pq_texture_info(in,e.size,0,&i));assert(i.width==w[j]&&i.height==h[j]&&i.format==format[j]);assert(!pq_texture_decode(in,e.size,0,out,sizeof(out)));assert(hash(out,w[j]*h[j]*4)==expected[j]);assert(pq_texture_decode(in,e.size,0,out,w[j]*h[j]*4-1)==PQ_TEX_CAPACITY);assert(pq_texture_info(in,e.size,1,&i));assert(pq_texture_info(in,8,0,&i));}
 fclose(fp);
 for(j=0;j<14;j++){assert(!pq_texture_format(j,&f));assert(f.gpu_format==j);}assert(pq_texture_format(14,&f));
 assert(pq_tmx_bpp(0)==32&&pq_tmx_bpp(1)==24&&pq_tmx_bpp(2)==16&&pq_tmx_bpp(10)==16&&pq_tmx_bpp(19)==8&&pq_tmx_bpp(27)==8&&pq_tmx_bpp(20)==4&&pq_tmx_bpp(36)==4&&pq_tmx_bpp(44)==4&&!pq_tmx_bpp(255));
 for(j=0;j<256;j++){pal[j*4]=(uint8_t)j;pal[j*4+1]=17;pal[j*4+2]=29;pal[j*4+3]=(uint8_t)j;}
 for(j=0;j<256;j++){k=(j&~24u)|((j&8u)*2u)|((j&16u)/2u);assert(pq_tmx_palette_entry(pal,j,8)==((k<<24)|0x111d00u|(k<128?k*2:255)));}
 for(j=0;j<16;j++)assert(pq_tmx_palette_entry(pal,j,4)==((j<<24)|0x111d00u|j*2));
 /* Known ETC1 individual-mode all-zero color/selector block: modifier +2. */
 memcpy(etc,"CTPK",4);etc[4]=1;etc[6]=1;etc[8]=64;etc[12]=32;etc[36]=32;etc[44]=12;etc[48]=8;etc[50]=8;
 assert(!pq_texture_decode(etc,sizeof(etc),0,out,sizeof(out)));for(j=0;j<64;j++)assert(out[4*j]==2&&out[4*j+1]==2&&out[4*j+2]==2&&out[4*j+3]==255);
 assert(pq_texture_decode(etc,sizeof(etc)-1,0,out,sizeof(out)));etc[44]=13;assert(pq_texture_info(etc,sizeof(etc),0,&i));
 /* 2x2, 24-bit BGR, bottom-left origin. */
 tga[2]=2;tga[12]=2;tga[14]=2;tga[16]=24;tga[18]=255;tga[23]=255;tga[25]=255;tga[27]=255;tga[28]=255;tga[29]=255;
 assert(!pq_tga_decode(tga,sizeof(tga),out,sizeof(out),&i));assert(i.width==2&&i.height==2&&out[0]==0&&out[1]==255&&out[2]==0&&out[3]==255&&out[8]==0&&out[9]==0&&out[10]==255);tga[17]=32;assert(!pq_tga_decode(tga,sizeof(tga),out,sizeof(out),&i));assert(out[2]==255);assert(pq_tga_decode(tga,29,out,sizeof(out),&i));
 puts("texture: PASS (3 original assets, format/palette checks, ETC1 and TGA fixtures, bounds)");return 0;
}
