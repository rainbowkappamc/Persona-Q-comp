#ifndef PQ_CRI_ORIGINAL_H
#define PQ_CRI_ORIGINAL_H
#include <stdint.h>
/* C99 translations of original USA executable routines; caller validates spans.
 * The disk-I/O adapter and header lifetime are not original code. */
static inline uint32_t pq_cri_le(const uint8_t *p,uint32_t n){uint32_t v=0;for(uint32_t i=0;i<n;i++)v|=(uint32_t)p[i]<<(8*i);return v;}
/* 004AE074..004AE138, success tail calls 004BC694. The original midpoint
 * and updated lower/upper bounds are narrowed to 16 bits. */
static inline int32_t pq_cri_awb_index(const uint8_t *ids,uint32_t count,uint32_t width,uint32_t id){
 int32_t lo=0,hi=(int32_t)count-1;uint32_t mid,v,d;
 if((int32_t)id<0||!count)return -1;
 for(;;){
  mid=(uint16_t)((lo+hi)/2);v=width==2||width==4?pq_cri_le(ids+mid*width,width):0;
  d=id-v;if(!d)return (int32_t)mid;
  if(lo>=hi)return -1;
  if(!(d&0x80000000u))lo=(uint16_t)(mid+1);
  else {if(mid){if(mid==(uint32_t)lo)return -1;mid=(uint16_t)(mid-1);}hi=(int32_t)mid;}
 }
}
/* 004BC694..004BC7B4, 004BC7B8..004BC7CC, 004BC858..004BC868,
 * 004BC8A4..004BC8B8. Original computes ceil(raw/alignment)*alignment,
 * then length = next raw offset - rounded start. Supported 2/4-byte
 * offsets and power-of-two alignment allow division-free equivalent. */
static inline void pq_cri_awb_range(const uint8_t *offsets,uint32_t width,uint32_t index,uint32_t alignment,uint32_t *start,uint32_t *length){
 uint32_t raw=pq_cri_le(offsets+index*width,width),next=pq_cri_le(offsets+(index+1)*width,width);
 *start=(raw+alignment-1)&~(alignment-1);*length=next-*start;
}
/* 00311CD4..00311DAC (types 0..5) and 00311DB0..00311E74
 * (64-bit values): row bytes are big-endian, constant descriptor values
 * are already native endian. The adapter keeps the on-disk constant bytes. */
static inline uint32_t pq_cri_utf_be32(const uint8_t *p,uint32_t width){
 if(width==1)return p[0];if(width==2)return (uint32_t)p[0]<<8|p[1];
 return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
}
static inline uint32_t pq_cri_utf_row_offset(uint32_t row_base,uint32_t stride,uint32_t row,uint32_t column_offset){return row_base+stride*row+column_offset;}
#endif
