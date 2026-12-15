#include "pq_startup.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct { uint32_t count,last; } Ctx;
static uint32_t read32(void *ctx,uint32_t a){(void)ctx;return a==0x1000?0x201:0x500;}
static uint16_t read16(void *ctx,uint32_t a){(void)ctx;assert(a==0x2000);return 0x1234;}
static void call(void *ctx,uint32_t a){Ctx *c=ctx;c->count++;c->last=a;}
int main(void){uint32_t words[]={1,2,3,4};pq_clear_bss(words+1,words+3);assert(words[0]==1&&words[1]==0&&words[2]==0&&words[3]==4);
Ctx c={0,0};pq_relative_ctors(0x1000,0x1008,read32,call,&c);assert(c.count==2&&c.last==0x1504);c.count=0;pq_absolute_ctors(0x1000,0x1008,read32,call,&c);assert(c.count==2&&c.last==0x500);pq_absolute_ctors(PQ_ABS_CTOR_BEGIN,PQ_ABS_CTOR_END,read32,call,&c);assert(c.count==2);uint32_t cursor=0x2000;assert(pq_read_u16_advance(&cursor,read16,&c)==0x1234&&cursor==0x2002);puts("startup: PASS");return 0;}
