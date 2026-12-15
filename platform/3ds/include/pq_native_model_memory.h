#ifndef PQ_NATIVE_MODEL_MEMORY_H
#define PQ_NATIVE_MODEL_MEMORY_H
#include <stddef.h>
#include <stdint.h>
/* Debug preview memory, separate from retail resource allocation. */
void *pq_model_malloc(size_t n);
void *pq_model_calloc(size_t n,size_t s);
void *pq_model_memcpy(void *d,const void *s,size_t n);
void *pq_model_memset(void *d,int c,size_t n);
void pq_model_free(void *p);
void pq_model_memory_reset(void);
uint32_t pq_model_memory_mark(void);
void pq_model_memory_rewind(uint32_t mark);
float pq_model_sin(float x);
float pq_model_cos(float x);
float pq_model_sqrt(float x);
#define malloc pq_model_malloc
#define calloc pq_model_calloc
#define memcpy pq_model_memcpy
#define memset pq_model_memset
#define free pq_model_free
#define sin pq_model_sin
#define cos pq_model_cos
#define sqrt pq_model_sqrt
#endif
