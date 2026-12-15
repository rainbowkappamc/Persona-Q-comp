#include <stdint.h>
#include <stddef.h>
/* Bounded scratch arena for debug-only model preview. Allocation headers
 * allow LIFO release; resetting on model change reclaims every allocation. */
static uint8_t pool[8u*1024u*1024u] __attribute__((aligned(16)));
static uint32_t used;
void *pq_model_malloc(size_t n){uint32_t start=(used+15u)&~15u,end;if(n>sizeof(pool)-16u||start>sizeof(pool)-16u-n)return 0;end=start+16u+(uint32_t)n;*(uint32_t*)(pool+start)=used;*(uint32_t*)(pool+start+4)=end;used=end;return pool+start+16u;}
void pq_model_free(void*p){uintptr_t x=(uintptr_t)p,b=(uintptr_t)pool;uint32_t *h;if(!p||x<b+16u||x>b+sizeof(pool))return;h=(uint32_t*)(x-16u);if(h[1]==used)used=h[0];}
void *pq_model_memcpy(void*d,const void*s,size_t n){uint8_t*a=d;const uint8_t*b=s;while(n--)*a++=*b++;return d;}
void *pq_model_memset(void*d,int c,size_t n){uint8_t*a=d;while(n--)*a++=(uint8_t)c;return d;}
void *pq_model_calloc(size_t n,size_t s){void*p;if(n!=1u)return 0;p=pq_model_malloc(s);if(p)pq_model_memset(p,0,s);return p;}
void pq_model_memory_reset(void){used=0;}
uint32_t pq_model_memory_mark(void){return used;}
void pq_model_memory_rewind(uint32_t mark){if(mark<=used)used=mark;}
/* Camera controls only, not retail math. Range reduction and Taylor series. */
float pq_model_sin(float x){float x2;while(x>3.14159265f)x-=6.2831853f;while(x< -3.14159265f)x+=6.2831853f;if(x>1.5707963f)x=3.14159265f-x;if(x< -1.5707963f)x=-3.14159265f-x;x2=x*x;return x*(1.0f+x2*(-0.166666667f+x2*(0.008333333f+x2*(-0.0001984127f+x2*0.00000275573f))));}
float pq_model_cos(float x){return pq_model_sin(x+1.5707963f);}
float pq_model_sqrt(float x){
#ifdef __arm__
    float y;__asm__("vsqrt.f32 %0,%1":"=t"(y):"t"(x));return y;
#else
    extern float sqrtf(float);return sqrtf(x);
#endif
}
/* Compiler ABI helpers for variable descriptor stride. */
uint64_t __aeabi_uidivmod(uint32_t a,uint32_t b){uint32_t q=0,r=0;int i;if(!b)return 0;for(i=31;i>=0;i--){uint32_t hi=r>>31;r=(r<<1)|((a>>i)&1u);if(hi||r>=b){r-=b;q|=1u<<i;}}return ((uint64_t)r<<32)|q;}
uint32_t __aeabi_uidiv(uint32_t a,uint32_t b){return (uint32_t)__aeabi_uidivmod(a,b);}
void __aeabi_memcpy(void*d,const void*s,size_t n){pq_model_memcpy(d,s,n);}
void __aeabi_memcpy4(void*d,const void*s,size_t n){pq_model_memcpy(d,s,n);}
void __aeabi_memclr(void*d,size_t n){pq_model_memset(d,0,n);}
void __aeabi_memclr4(void*d,size_t n){pq_model_memset(d,0,n);}
void __aeabi_memcpy8(void*d,const void*s,size_t n){pq_model_memcpy(d,s,n);}
void __aeabi_memclr8(void*d,size_t n){pq_model_memset(d,0,n);}
