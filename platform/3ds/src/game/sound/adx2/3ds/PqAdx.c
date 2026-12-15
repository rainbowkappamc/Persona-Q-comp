#include "pq_audio.h"
#include "pq_cri_original.h"
static uint32_t le(const uint8_t *p,uint32_t n){uint32_t x=0,i;for(i=0;i<n;i++)x|=(uint32_t)p[i]<<(8*i);return x;}
static uint32_t be(const uint8_t *p,uint32_t n){uint32_t x=0;while(n--)x=(x<<8)|*p++;return x;}
static uint32_t member(const PqAssets *a,const PqAssetEntry *e,const PqWave *w,uint32_t off,void *p,uint32_t n){if(off>w->size||n>w->size-off||w->offset>e->size||w->size>e->size-w->offset)return PQ_AUDIO_INVALID;return pq_assets_read(a,e,w->offset+off,p,n);}
/* Original AWB handle holds a resident header/ID/offset table. This adapter
 * reads that same region into persistent BSS, never onto the ARM stack. */
#define AWB_META_CAP (16u+65535u*4u+65536u*4u)
static uint8_t awb_meta[AWB_META_CAP];
uint32_t pq_awb_find(const PqAssets *a,const PqAssetEntry *e,uint32_t id,PqWave *w){
 uint8_t h[16];uint32_t count,align,os,is,t,bytes,r,raw,start,length,next;int32_t index;
 r=pq_assets_read(a,e,0,h,16);if(r)return r;
 if(h[0]!='A'||h[1]!='F'||h[2]!='S'||h[3]!='2'||h[4]!=1)return PQ_AUDIO_INVALID;
 os=h[5];is=h[6];count=le(h+8,4);align=le(h+12,2);
 if((os!=2&&os!=4)||(is!=2&&is!=4)||!count||count>65535u||!align||(align&(align-1)))return PQ_AUDIO_INVALID;
 t=count*is;bytes=t+(count+1)*os;
 if(e->size<16||bytes>e->size-16||bytes>sizeof(awb_meta))return PQ_AUDIO_INVALID;
 r=pq_assets_read(a,e,16,awb_meta,bytes);if(r)return r;
 index=pq_cri_awb_index(awb_meta,count,is,id);if(index<0)return PQ_AUDIO_INVALID;
 raw=le(awb_meta+t+(uint32_t)index*os,os);next=le(awb_meta+t+((uint32_t)index+1)*os,os);
 if(raw>UINT32_MAX-(align-1))return PQ_AUDIO_INVALID;
 pq_cri_awb_range(awb_meta+t,os,(uint32_t)index,align,&start,&length);
 if(start<16+bytes||next<start||next>e->size)return PQ_AUDIO_INVALID;
 w->offset=start;w->size=length;return 0;
}
uint32_t pq_adx_open(const PqAssets *a,const PqAssetEntry *e,const PqWave *w,PqAdx *d){
 uint8_t h[56],m[6];uint32_t r,i,blocks,framebytes;
 r=member(a,e,w,0,h,sizeof(h));if(r)return r;
 if(be(h,2)!=0x8000||h[4]!=3||h[5]!=18||h[6]!=4||h[18]!=4||h[19]!=0)return PQ_AUDIO_UNSUPPORTED;
 d->channels=h[7];d->rate=be(h+8,4);d->samples=be(h+12,4);d->data_offset=be(h+2,2)+4;
 if(d->rate!=32728||be(h+16,2)!=500||d->channels<1||d->channels>2)return PQ_AUDIO_UNSUPPORTED;
 if(!d->samples||d->samples>0x10000000u||d->data_offset<38||d->data_offset>w->size)return PQ_AUDIO_INVALID;
 blocks=(d->samples+31)/32;framebytes=18*d->channels;if(blocks*framebytes>w->size-d->data_offset)return PQ_AUDIO_INVALID;
 r=member(a,e,w,d->data_offset-6,m,6);if(r)return r;if(m[0]!='('||m[1]!='c'||m[2]!=')'||m[3]!='C'||m[4]!='R'||m[5]!='I')return PQ_AUDIO_INVALID;
 for(i=0;i<2;i++){d->h1[i]=d->h2[i]=0;if(i<d->channels){d->h1[i]=(int16_t)be(h+24+4*i,2);d->h2[i]=(int16_t)be(h+26+4*i,2);}}
 d->loop_start=0;d->loop_end=0;
 /* ADX v4 stores at least 8 bytes of initial history before the loop fields. */
 if(d->data_offset>=62&&be(h+36,4)==1){d->loop_start=be(h+40,4);d->loop_end=be(h+48,4);if(d->loop_start>=d->loop_end||d->loop_end>d->samples)return PQ_AUDIO_INVALID;}
 return 0;
}
/* Input is read in batches; PCM output is planar for native DMA playback.
 * Coefficients rounded from the observed 32728 Hz/500 Hz header (Q12).
 * This is a format reimplementation, not a translated retail CPU routine. */
static uint32_t decode(const PqAssets *a,const PqAssetEntry *e,const PqWave *w,const PqAdx *d,int16_t *pcm,uint32_t capacity,uint32_t interleaved){
 uint8_t buf[36*128];uint32_t b=0,blocks=(d->samples+31)/32,fb=18*d->channels,n,r,i,c,j,k,sample;int32_t h1[2],h2[2],v,s,scale;const uint8_t *p;
 if(!pcm||!d->channels||d->channels>2||d->samples>(capacity>>(d->channels==2)))return PQ_AUDIO_CAPACITY;
 for(c=0;c<2;c++){h1[c]=d->h1[c];h2[c]=d->h2[c];}
 while(b<blocks){n=blocks-b;if(n>128)n=128;r=member(a,e,w,d->data_offset+b*fb,buf,n*fb);if(r)return r;
 for(i=0;i<n;i++)for(c=0;c<d->channels;c++){
 p=buf+i*fb+c*18;scale=(int32_t)be(p,2);if(scale&0x8000)return PQ_AUDIO_INVALID;
 for(j=0;j<32;j++){k=p[2+j/2];s=(int32_t)((j&1)?k&15:k>>4);if(s>=8)s-=16;v=s*scale+((7058*h1[c]-3041*h2[c])>>12);if(v>32767)v=32767;if(v< -32768)v=-32768;h2[c]=h1[c];h1[c]=v;sample=(b+i)*32+j;if(sample<d->samples)pcm[interleaved?sample*d->channels+c:c*d->samples+sample]=(int16_t)v;}
 }
 b+=n;
 }
 return 0;
}

uint32_t pq_adx_decode(const PqAssets *a,const PqAssetEntry *e,const PqWave *w,const PqAdx *d,int16_t *pcm,uint32_t capacity){return decode(a,e,w,d,pcm,capacity,0);}
uint32_t pq_adx_decode_stereo(const PqAssets *a,const PqAssetEntry *e,const PqWave *w,const PqAdx *d,int16_t *pcm,uint32_t capacity){return decode(a,e,w,d,pcm,capacity,1);}

/* Bounded stereo chunk decoder, using the same ADX predictor as full decode.
 * Save the predictor state immediately before the block containing loop_start. */
void pq_adx_stream_init(PqAdxStream *s,const PqAdx *d){
 uint32_t i;s->pos=0;s->block=0;s->loop_saved=0;
 for(i=0;i<2;i++){s->h1[i]=d->h1[i];s->h2[i]=d->h2[i];s->loop_h1[i]=0;s->loop_h2[i]=0;}
}
uint32_t pq_adx_stream_chunk(const PqAssets *a,const PqAssetEntry *e,const PqWave *w,const PqAdx *d,PqAdxStream *s,int16_t *pcm,uint32_t cap,uint32_t *written){
 uint8_t *buf=s->input;uint32_t end=d->loop_end?d->loop_end:d->samples,loop=d->loop_end?d->loop_start:0;
 uint32_t target,b,n,i,c,j,k,frame,fb=d->channels*18u,r,first;int32_t v,delta,scale;
 *written=0;if(!cap||!pcm||!d->channels||d->channels>2||!end||loop>=end)return PQ_AUDIO_INVALID;
 if(s->pos==end){if(!s->loop_saved)return PQ_AUDIO_INVALID;s->pos=loop;s->block=loop/32u;for(c=0;c<2;c++){s->h1[c]=s->loop_h1[c];s->h2[c]=s->loop_h2[c];}}
 first=s->pos;target=end-first>cap?first+cap:end;
 /* Intermediate chunks end on a frame boundary, final chunk can be partial. */
 if(target<end)target&=~31u;
 if(target<=first||s->block!=first/32u)return PQ_AUDIO_INVALID;
 b=s->block;
 while(b<(target+31u)/32u){
  n=(target+31u)/32u-b;if(n>PQ_ADX_BATCH_BLOCKS)n=PQ_ADX_BATCH_BLOCKS;
  r=member(a,e,w,d->data_offset+b*fb,buf,n*fb);if(r)return r;
  for(i=0;i<n;i++){
   if(b+i==loop/32u&&!s->loop_saved){for(c=0;c<2;c++){s->loop_h1[c]=s->h1[c];s->loop_h2[c]=s->h2[c];}s->loop_saved=1;}
   for(c=0;c<d->channels;c++){
    const uint8_t *p=buf+i*fb+c*18u;scale=(int32_t)be(p,2);if(scale&0x8000)return PQ_AUDIO_INVALID;
    for(j=0;j<32u;j++){
     k=p[2+j/2];delta=(int32_t)((j&1u)?k&15u:k>>4);if(delta>=8)delta-=16;
     v=delta*scale+((7058*s->h1[c]-3041*s->h2[c])>>12);if(v>32767)v=32767;if(v< -32768)v=-32768;
     s->h2[c]=s->h1[c];s->h1[c]=v;frame=(b+i)*32u+j;
     if(frame>=first&&frame<target){pcm[(frame-first)*2u+c]=(int16_t)v;if(d->channels==1)pcm[(frame-first)*2u+1u]=(int16_t)v;}
    }
   }
  }
  b+=n;
 }
 s->pos=target;s->block=b;*written=target-first;return 0;
}
