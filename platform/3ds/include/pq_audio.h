#ifndef PQ_AUDIO_H
#define PQ_AUDIO_H
#include "pq_assets.h"
#define PQ_AUDIO_INVALID 0x50512001u
#define PQ_AUDIO_UNSUPPORTED 0x50512002u
#define PQ_AUDIO_CAPACITY 0x50512003u
/* First pass: original AFS2 and unencrypted ADX type 3/v4, 32728 Hz/500 Hz. */
typedef struct { uint32_t offset,size; } PqWave;
typedef struct { uint32_t channels,rate,samples,data_offset,loop_start,loop_end; int32_t h1[2],h2[2]; } PqAdx;
uint32_t pq_awb_find(const PqAssets*,const PqAssetEntry*,uint32_t,PqWave*);
uint32_t pq_adx_open(const PqAssets*,const PqAssetEntry*,const PqWave*,PqAdx*);
uint32_t pq_adx_decode(const PqAssets*,const PqAssetEntry*,const PqWave*,const PqAdx*,int16_t*,uint32_t);
uint32_t pq_adx_decode_stereo(const PqAssets*,const PqAssetEntry*,const PqWave*,const PqAdx*,int16_t*,uint32_t);
/* Caller-owned read workspace: the 3DS runtime keeps this state in BSS. */
#define PQ_ADX_BATCH_BLOCKS 512u
typedef struct {uint32_t pos,block,loop_saved;int32_t h1[2],h2[2],loop_h1[2],loop_h2[2];uint8_t input[36u*PQ_ADX_BATCH_BLOCKS];} PqAdxStream;
void pq_adx_stream_init(PqAdxStream*,const PqAdx*);
uint32_t pq_adx_stream_chunk(const PqAssets*,const PqAssetEntry*,const PqWave*,const PqAdx*,PqAdxStream*,int16_t*,uint32_t,uint32_t*);
#endif
