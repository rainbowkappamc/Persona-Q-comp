#ifndef PQVIEW_CORE_H
#define PQVIEW_CORE_H
#include "pq_audio.h"
#include "pq_texture.h"
typedef struct {const uint8_t *data; uint32_t size;} ViewFile;
int view_texture(ViewFile f,uint32_t idx,PqTextureInfo *info,uint8_t *rgba,uint32_t capacity);
int view_adx(ViewFile f,PqAdx *info,int16_t *pcm,uint32_t capacity);
#endif
