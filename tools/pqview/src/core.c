#include "pqview_core.h"
#include <stddef.h>
/* Raw-file adapter, not a CPK reader. Reuse original engine decoder verbatim. */
uint32_t pq_assets_read(const PqAssets *a,const PqAssetEntry *e,uint32_t off,void *dst,uint32_t n){
 const ViewFile *f=a->ctx;uint32_t i;uint8_t *p=dst;
 if(!f||!dst||off>e->size||n>e->size-off||e->offset>f->size||e->size>f->size-e->offset)return PQ_AUDIO_INVALID;
 for(i=0;i<n;i++){p[i]=f->data[e->offset+off+i];}return 0;
}
int view_texture(ViewFile f,uint32_t idx,PqTextureInfo *info,uint8_t *rgba,uint32_t cap){
 int r;if(f.size<4||f.data[0]!='C'||f.data[1]!='T'||f.data[2]!='P'||f.data[3]!='K')return PQ_TEX_UNSUPPORTED;
 r=pq_texture_info(f.data,f.size,idx,info);if(r||!rgba)return r;return pq_texture_decode(f.data,f.size,idx,rgba,cap);
}
int view_adx(ViewFile f,PqAdx *info,int16_t *pcm,uint32_t cap){
 PqAssets a={0};PqAssetEntry e={0};PqWave w={0};uint32_t r;a.ctx=&f;a.size=f.size;e.size=f.size;w.size=f.size;
 r=pq_adx_open(&a,&e,&w,info);if(r||!pcm)return (int)r;return (int)pq_adx_decode_stereo(&a,&e,&w,info,pcm,cap);
}
