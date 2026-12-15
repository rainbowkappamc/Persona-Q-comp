#ifndef PQ_RUNTIME_H
#define PQ_RUNTIME_H
#include <stdint.h>
/* All addresses are guest addresses. The caller owns guest memory and unresolved calls. */
typedef struct {
    void *ctx;
    uint32_t (*read)(void *, uint32_t, unsigned);
    void (*write)(void *, uint32_t, unsigned, uint32_t);
    uint32_t (*call)(void *, uint32_t, uint32_t, uint32_t);
} PqRuntime;
void pq_entry_dispatch(PqRuntime *r);
uint32_t pq_runtime_poll(PqRuntime *r);
void pq_counter_tick(PqRuntime *r);
void pq_buffer_init(PqRuntime *r);
uint32_t pq_mode_is_six(PqRuntime *r);
void pq_countdown_a(PqRuntime *r);
void pq_countdown_b(PqRuntime *r);
uint32_t pq_task_step(PqRuntime *r, uint32_t task);
void pq_task_dispatch(PqRuntime *r);
void pq_memory_layout(uint32_t reserve_a, uint32_t reserve_b, uint32_t available, uint32_t *base, uint32_t *size);
#endif
