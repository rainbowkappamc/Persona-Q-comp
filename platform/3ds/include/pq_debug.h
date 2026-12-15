#ifndef PQ_DEBUG_H
#define PQ_DEBUG_H
#include <stdint.h>
#define PQ_KEY_A     (1u<<0)
#define PQ_KEY_B     (1u<<1)
#define PQ_KEY_START (1u<<3)
#define PQ_KEY_RIGHT (1u<<4)
#define PQ_KEY_LEFT  (1u<<5)
#define PQ_KEY_UP    (1u<<6)
#define PQ_KEY_DOWN  (1u<<7)
#define PQ_DEBUG_REDRAW 1u
#define PQ_DEBUG_MUSIC  2u
#define PQ_DEBUG_GRAPHICS 4u
#define PQ_DEBUG_VISIBILITY 8u
#define PQ_DEBUG_PICK_MUSIC 16u
#define PQ_DEBUG_PICK_GRAPHICS 32u
#define PQ_DEBUG_PICK_MODEL 64u
#define PQ_DEBUG_PAGE 18u
#define PQ_DEBUG_MAX_ENTRIES 4096u
#define PQ_DEBUG_NONE 0xffffffffu
typedef struct { char label[64], path[120]; uint32_t index; } PqDebugEntry;
typedef struct { uint32_t opened, selected, music, graphics, previous, captured; uint32_t submenu, cursor[3], count[3], active[3], requested[3], repeat, error; } PqDebug;
void pq_debug_init(PqDebug *d);
/* Return changes, with game buttons suppressed while modal, including close. */
uint32_t pq_debug_input(PqDebug *d,uint32_t held,uint32_t *game_pressed);
void pq_debug_draw(uint8_t *fb,const PqDebug *d,uint32_t audio_ok);
void pq_debug_draw_catalog(uint8_t *fb,const PqDebug *d,const PqDebugEntry *entries);
/* HID shared-memory pad ring: current index at word 4, entries at word 10. */
uint32_t pq_debug_read_pad(const volatile uint32_t *shared,uint32_t fallback);
void pq_debug_draw_missing(uint8_t *fb,const char *path);
uint32_t pq_debug_read_circle(const volatile uint32_t *shared);
#endif
