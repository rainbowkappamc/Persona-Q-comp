#ifndef PQ_MODEL_H
#define PQ_MODEL_H
#include "pq_runtime.h"
/* Exact guest-address translations. Caller provides valid mapped memory,
 * including the wrapper and index accepted by the original ARM code. */
uint32_t pq_model_relative(PqRuntime *, uint32_t field);
uint32_t pq_model_count(PqRuntime *, uint32_t wrapper);
uint32_t pq_model_entry(PqRuntime *, uint32_t wrapper, uint32_t index);
uint32_t pq_model_flags(uint32_t flags);
void pq_model_identity(PqRuntime *, uint32_t matrix);
void pq_model_record_init(PqRuntime *, uint32_t record);
uint32_t pq_model_shape_count(PqRuntime *,uint32_t wrapper);
uint32_t pq_model_shape(PqRuntime *,uint32_t wrapper,uint32_t index);
uint32_t pq_shape_attribute_count(PqRuntime *,uint32_t wrapper);
uint32_t pq_shape_attribute(PqRuntime *,uint32_t wrapper,uint32_t index);
uint32_t pq_model_mesh_count(PqRuntime *,uint32_t wrapper);
#endif
