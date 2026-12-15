#include "pq_texture.h"
/* Direct reconstruction of ARM 0x14ece0 and 0x14fd24. */
uint32_t pq_tmx_bpp(uint32_t t){switch(t){case 0:return 32;case 1:return 24;case 2:case 10:return 16;case 19:case 27:return 8;case 20:case 36:case 44:return 4;default:return 0;}}
uint32_t pq_tmx_palette_bpp(uint32_t t){switch(t){case 0:return 32;case 2:case 10:return 16;default:return 0;}}
/* 0x14de38 and 0x14de84: Packed register word in original routine is
 * 0xRRGGBBAA. 8-bit CLUT index swaps bits 3 and 4. */
uint32_t pq_tmx_palette_entry(const uint8_t *p,uint32_t i,uint32_t bits){
 uint32_t a;if(bits==8)i=(i&0xe7u)|((i&16u)>>1)|((i&8u)<<1);p+=i*4;
 a=p[3]>=128u?255u:(uint32_t)p[3]*2u;
 return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|a;
}
