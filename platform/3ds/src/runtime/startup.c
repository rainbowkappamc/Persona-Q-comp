#include "pq_startup.h"
/* 0x00100024..0x0010003f ARM: literals at 0x100040 and 0x100044. */
void pq_clear_bss(uint32_t *begin,uint32_t *end) {
    while (begin<end) *begin++=0;
}
/* 0x00100d60..0x00100d79 Thumb: each target is relative to its own slot.
 * Host read/call callbacks replace direct guest memory accesses and BLX. */
void pq_relative_ctors(uint32_t begin,uint32_t end,pq_read32 read,pq_call call,void *ctx) {
    while (begin!=end) { call(ctx,begin+read(ctx,begin)); begin+=4; }
}
/* 0x00101198..0x001011c3 ARM: table of absolute guest function pointers.
 * In this exact game build both table endpoints are 0x004f0d9c. */
void pq_absolute_ctors(uint32_t begin,uint32_t end,pq_read32 read,pq_call call,void *ctx) {
    while (begin<end) { call(ctx,read(ctx,begin)); begin+=4; }
}
/* 0x00100d84..0x00100d8d Thumb: original object field is at +0x10.
 * Caller passes the address of that guest cursor field. */
uint16_t pq_read_u16_advance(uint32_t *cursor,pq_read16 read,void *ctx) {
    uint32_t old=*cursor; *cursor=old+2; return read(ctx,old);
}
