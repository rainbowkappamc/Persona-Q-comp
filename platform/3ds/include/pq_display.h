#ifndef PQ_DISPLAY_H
#define PQ_DISPLAY_H
#include <stdint.h>
/* 3DS RGB8 LCD storage is BGR, columns bottom to top. */
void pq_display_compose(uint8_t *fb,uint32_t screen_w,const uint8_t *rgba,uint32_t src_w,uint32_t src_h,uint32_t draw_w,uint32_t draw_h,uint8_t background);
void pq_display_native_region(uint8_t *fb,uint32_t screen_w,const uint8_t *rgba,uint32_t src_w,uint32_t src_h,uint32_t crop_x,uint32_t crop_y,uint8_t background);
void pq_display_error(uint8_t *fb,uint32_t screen_w,uint32_t result);
#endif
