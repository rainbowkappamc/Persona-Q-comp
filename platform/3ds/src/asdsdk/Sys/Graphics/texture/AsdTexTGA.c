#include "pq_texture.h"
/* Header fields traced at 0x135b44..0x135ba8. Portable subset of pixel
 * conversion: non-colormapped, uncompressed BGR/BGRA, both origin bits. */
int pq_tga_decode(const uint8_t *d,uint32_t n,uint8_t *o,uint32_t cap,PqTextureInfo *info){
 uint32_t w,h,b,x,y,k,off,pixels;const uint8_t *p;uint8_t *q;
 if(!d||!o||n<18)return PQ_TEX_INVALID;
 if(d[1]||d[2]!=2||(d[16]!=24&&d[16]!=32)||(d[17]&0xc0))return PQ_TEX_UNSUPPORTED;
 w=(uint32_t)d[12]|((uint32_t)d[13]<<8);h=(uint32_t)d[14]|((uint32_t)d[15]<<8);b=d[16]/8u;off=18u+d[0];
 if(!w||!h||w>4096||h>4096||off>n)return PQ_TEX_INVALID;
 pixels=w*h;if(pixels*b>n-off)return PQ_TEX_INVALID;if(pixels>cap/4u)return PQ_TEX_CAPACITY;
 for(y=0;y<h;y++)for(x=0;x<w;x++){k=((d[17]&32u)?y:h-1-y)*w+((d[17]&16u)?w-1-x:x);p=d+off+k*b;q=o+4*(y*w+x);q[0]=p[2];q[1]=p[1];q[2]=p[0];q[3]=b==4?p[3]:255;}
 if(info){info->width=w;info->height=h;info->format=b==4?0:1;info->offset=off;info->size=pixels*b;info->count=1;}return 0;
}
