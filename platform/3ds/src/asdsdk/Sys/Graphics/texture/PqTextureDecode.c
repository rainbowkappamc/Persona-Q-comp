#include "pq_texture.h"
static uint32_t u16(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p){return u16(p)|(u16(p+2)<<16);}
static int magic(const uint8_t *p,const char *s){return p[0]==s[0]&&p[1]==s[1]&&p[2]==s[2]&&p[3]==s[3];}
static uint32_t e4(uint32_t x){return x*17u;}
static int e5(int x){return (x<<3)|(x>>2);}
static int sign3(int x){return x&4?x-8:x;}
static uint8_t clamp(int x){return (uint8_t)(x<0?0:x>255?255:x);}
static void rgba(uint8_t *q,uint32_t c){q[0]=(uint8_t)(c>>24);q[1]=(uint8_t)(c>>16);q[2]=(uint8_t)(c>>8);q[3]=(uint8_t)c;}
/* GPU ETC1/ETC1A4 software equivalent, not a translated ARM pixel routine.
 * PICA stores little-endian block words, alpha before color, 8x8 tiles. */
static int etc(const uint8_t *p,uint8_t *dst,uint32_t stride,uint32_t w,uint32_t h,int alpha){
 static const int mods[8][4]={{2,8,-2,-8},{5,17,-5,-17},{9,29,-9,-29},{13,42,-13,-42},{18,60,-18,-60},{24,80,-24,-80},{33,106,-33,-106},{47,183,-47,-183}};
 const uint8_t *a=p;uint32_t lo,hi,x,y,k,s,t,flip,diff;int c[2][3],j,m;uint8_t *q;
 if(alpha)p+=8;
 lo=u32(p);hi=u32(p+4);flip=hi&1u;diff=(hi>>1)&1u;
 for(j=0;j<3;j++){uint32_t v=(hi>>(24-8*j))&255u;if(diff){int base=(int)(v>>3),next=base+sign3((int)(v&7));if(next<0||next>31)return PQ_TEX_INVALID;c[0][j]=e5(base);c[1][j]=e5(next);}else{c[0][j]=(int)e4(v>>4);c[1][j]=(int)e4(v&15);}}
 for(y=0;y<h;y++)for(x=0;x<w;x++){k=x*4+y;s=flip?(y>=2):(x>=2);t=s?((hi>>2)&7u):((hi>>5)&7u);m=mods[t][((lo>>k)&1u)|(((lo>>(k+16))&1u)<<1)];q=dst+4*(y*stride+x);for(j=0;j<3;j++)q[j]=clamp(c[s][j]+m);q[3]=alpha?(uint8_t)e4((a[k>>1]>>((k&1)*4))&15u):255;}
 return 0;
}
int pq_texture_info(const uint8_t *d,uint32_t n,uint32_t idx,PqTextureInfo *o){
 uint32_t w,h,f,off,len,count,p,base,area,bpp;PqTextureFormat fmt;
 if(!d||!o||n<16)return PQ_TEX_INVALID;
 if(magic(d,"CTPK")){
  if(n<32||u16(d+4)!=1)return PQ_TEX_INVALID;
  count=u16(d+6);if(!count||idx>=count||count>(n-32)/32)return PQ_TEX_INVALID;
  base=u32(d+8);area=u32(d+12);if(base>n||area>n-base)return PQ_TEX_INVALID;
  p=32+idx*32;len=u32(d+p+4);off=u32(d+p+8);f=u32(d+p+12);w=u16(d+p+16);h=u16(d+p+18);
  if(off>area||len>area-off)return PQ_TEX_INVALID;
  off+=base;
 }else if(magic(d,"STEX")){
  if(n<36||idx)return PQ_TEX_INVALID;
  w=u32(d+12);h=u32(d+16);off=u32(d+32);count=1;
  if(u32(d+8)!=0xde1u||off<36||off>n)return PQ_TEX_INVALID;
  f=14;for(p=0;p<14;p++){pq_texture_format(p,&fmt);if(fmt.gl_format==u32(d+24)&&(p>=12||fmt.gl_type==u32(d+20))){f=p;break;}}
  len=n-off;
 }else if(n>=64&&magic(d+8,"TMX0")){
  if(idx)return PQ_TEX_INVALID;
  w=u16(d+18);h=u16(d+20);f=d[22];count=1;off=64;
  bpp=pq_tmx_bpp(f);if((bpp!=4&&bpp!=8)||d[16]!=1||pq_tmx_palette_bpp(d[17])!=32)return PQ_TEX_UNSUPPORTED;
  off+=(1u<<bpp)*4u;len=u32(d+4);if(len>n||len<off)return PQ_TEX_INVALID;len-=off;
  if(!w||!h||w>4096||h>4096||(bpp==4&&(w&1))||w*h*bpp/8>len)return PQ_TEX_INVALID;
  o->width=w;o->height=h;o->format=0x100u|f;o->offset=off;o->size=len;o->count=1;return 0;
 }else return PQ_TEX_UNSUPPORTED;
 if(f!=12&&f!=13)return PQ_TEX_UNSUPPORTED;
 if(!w||!h||w>4096||h>4096||off>n||len>n-off)return PQ_TEX_INVALID;
 if(((w+7)/8)*((h+7)/8)*(f==13?64u:32u)>len)return PQ_TEX_INVALID;
 o->width=w;o->height=h;o->format=f;o->offset=off;o->size=len;o->count=count;return 0;
}
int pq_texture_decode(const uint8_t *d,uint32_t n,uint32_t idx,uint8_t *o,uint32_t cap){
 PqTextureInfo i;uint32_t x,y,bx,by,px,py,k,bpp,step,w,h;int r;const uint8_t *p;
 if(!o)return PQ_TEX_INVALID;
 r=pq_texture_info(d,n,idx,&i);if(r)return r;
 w=i.width;h=i.height;if(w*h>cap/4u)return PQ_TEX_CAPACITY;p=d+i.offset;
 if(i.format&0x100u){bpp=pq_tmx_bpp(i.format&255u);for(k=0;k<w*h;k++){uint32_t v=bpp==4?(p[k/2]>>((k&1)*4))&15u:p[k];rgba(o+k*4,pq_tmx_palette_entry(d+64,v,bpp));}return 0;}
 step=i.format==13?16:8;
 for(y=0;y<h;y+=8)for(x=0;x<w;x+=8)for(by=0;by<8;by+=4)for(bx=0;bx<8;bx+=4){px=x+bx;py=y+by;if(px<w&&py<h){r=etc(p,o+4*(py*w+px),w,w-px<4?w-px:4,h-py<4?h-py:4,i.format==13);if(r)return r;}p+=step;}
 return 0;
}
