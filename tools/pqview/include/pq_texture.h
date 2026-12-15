#ifndef PQ_TEXTURE_H
#define PQ_TEXTURE_H
#include <stdint.h>
/* Original GPU format numbers, from retail table at 0x004d0c98. */
typedef struct { uint32_t gl_format, gl_type, bits, gpu_format; } PqTextureFormat;
typedef struct { uint32_t width,height,format,offset,size,count; } PqTextureInfo;
enum { PQ_TEX_OK=0, PQ_TEX_INVALID=1, PQ_TEX_UNSUPPORTED=2, PQ_TEX_CAPACITY=3 };
int pq_texture_format(uint32_t format,PqTextureFormat *out);
uint32_t pq_tmx_bpp(uint32_t type);
uint32_t pq_tmx_palette_bpp(uint32_t type);
uint32_t pq_tmx_palette_entry(const uint8_t *palette,uint32_t index,uint32_t bits);
/* Original payload; no preconversion. RGBA8 output in top-to-bottom stored row order. */
int pq_texture_info(const uint8_t *data,uint32_t size,uint32_t index,PqTextureInfo *out);
int pq_texture_decode(const uint8_t *data,uint32_t size,uint32_t index,uint8_t *rgba,uint32_t capacity);
int pq_tga_decode(const uint8_t *data,uint32_t size,uint8_t *rgba,uint32_t capacity,PqTextureInfo *out);
#endif
