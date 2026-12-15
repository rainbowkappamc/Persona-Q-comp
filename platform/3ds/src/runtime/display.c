#include "pq_display.h"
/* Center the original image, preserving aspect ratio and alpha. Integer stepping
 * avoids division helpers in the freestanding ARM11 build. */
void pq_display_compose(uint8_t *fb,uint32_t screen_w,const uint8_t *rgba,uint32_t src_w,uint32_t src_h,uint32_t draw_w,uint32_t draw_h,uint8_t bg) {
    uint32_t i,x,y,sx=0,sy=0,ex=0,ey=0,ox,oy;
    for(i=0;i<screen_w*240u*3u;i++) fb[i]=bg;
    if(!rgba||!src_w||!src_h||!draw_w||!draw_h||draw_w>screen_w||draw_h>240u) return;
    ox=(screen_w-draw_w)/2u; oy=(240u-draw_h)/2u;
    for(y=0;y<draw_h;y++) {
        sx=0;ex=0;
        for(x=0;x<draw_w;x++) {
            const uint8_t *s=rgba+4u*(sy*src_w+sx);
            uint8_t *d=fb+3u*((ox+x)*240u+239u-(oy+y));
            uint32_t a=s[3],b=(255u-a)*bg;
            d[0]=(uint8_t)((s[2]*a+b+127u)/255u);
            d[1]=(uint8_t)((s[1]*a+b+127u)/255u);
            d[2]=(uint8_t)((s[0]*a+b+127u)/255u);
            ex+=src_w;while(ex>=draw_w){ex-=draw_w;sx++;}
        }
        ey+=src_h;while(ey>=draw_h){ey-=draw_h;sy++;}
    }
}

/* Copy an unscaled visible region from a padded texture. No resampling. */
void pq_display_native_region(uint8_t *fb,uint32_t screen_w,const uint8_t *rgba,uint32_t src_w,uint32_t src_h,uint32_t crop_x,uint32_t crop_y,uint8_t bg) {
    uint32_t i,x,y;
    for(i=0;i<screen_w*240u*3u;i++) fb[i]=bg;
    if(!rgba||crop_x>src_w||screen_w>src_w-crop_x||crop_y>src_h||240u>src_h-crop_y) return;
    for(y=0;y<240u;y++) for(x=0;x<screen_w;x++) {
        const uint8_t *s=rgba+4u*((crop_y+y)*src_w+crop_x+x);
        uint8_t *d=fb+3u*(x*240u+239u-y);
        uint32_t a=s[3],b=(255u-a)*bg;
        d[0]=(uint8_t)((s[2]*a+b+127u)/255u);
        d[1]=(uint8_t)((s[1]*a+b+127u)/255u);
        d[2]=(uint8_t)((s[0]*a+b+127u)/255u);
    }
}

/* Failure-only diagnostic: eight hex digits of the FS/decoder result. */
void pq_display_error(uint8_t *fb,uint32_t w,uint32_t result) {
    static const uint16_t glyph[16]={0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,0x7bed,0x6bae,0x7927,0x6b6e,0x79e7,0x79e4};
    uint32_t i,x,y,k,l,digit,ox=(w-188u)/2u;
    for(i=0;i<w*240u;i++){fb[i*3]=30;fb[i*3+1]=22;fb[i*3+2]=92;}
    for(i=0;i<8;i++) {
        digit=(result>>(28u-i*4u))&15u;
        for(y=0;y<5;y++)for(x=0;x<3;x++)if(glyph[digit]&(1u<<(14u-y*3u-x)))
            for(k=0;k<5;k++)for(l=0;l<5;l++) {
                uint8_t *p=fb+3u*((ox+i*24u+x*5u+k)*240u+239u-(107u+y*5u+l));
                p[0]=p[1]=p[2]=255;
            }
    }
}
