#include "pq_assets.h"
#include "pq_cri_original.h"
#define BAD 0x50510001u
#define MISSING 0x50510002u
static uint8_t table[512u*1024u];
static uint8_t compressed[2u*1024u*1024u];
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t be(const uint8_t *p){return (uint32_t)p[3]|(uint32_t)p[2]<<8|(uint32_t)p[1]<<16|(uint32_t)p[0]<<24;}
static uint32_t eq(const uint8_t *a,const char *b){while(*a&&*a==(uint8_t)*b){a++;b++;}return !*a&&!*b;}
static uint32_t match(const uint8_t *a,const char *b,uint32_t n){while(n--)if(*a++!=(uint8_t)*b++)return 0;return 1;}
/* FS self-RomFS exposes the Level 3 filesystem; accept a raw IVFC view too. */
uint32_t pq_romfs_cpk(void *ctx,PqAssetRead rd,uint32_t size,uint32_t *base,uint32_t *length){
 uint8_t h[96],e[32],name[16];uint32_t r,l3=0,meta,metasize,fd,dir,i,off,n;
 if(size<96)return BAD;
 r=rd(ctx,0,h,96);if(r)return r;
 if(match(h,"IVFC",4)){uint32_t m=le(h+8);if(m>size-96)return BAD;l3=(96+m+4095u)&~4095u;if(l3>size-40)return BAD;r=rd(ctx,l3,h,40);if(r)return r;}
 if(le(h)!=40)return BAD;
 dir=le(h+12);meta=le(h+28);metasize=le(h+32);fd=le(h+36);
 if(dir>size-l3-24||meta>size-l3||metasize>size-l3-meta||fd>size-l3)return BAD;
 r=rd(ctx,l3+dir,e,24);if(r)return r;i=le(e+12);
 while(i!=UINT32_MAX){if(i>metasize||metasize-i<32)return BAD;r=rd(ctx,l3+meta+i,e,32);if(r)return r;n=le(e+28);
 if(n==16&&metasize-i>=48){r=rd(ctx,l3+meta+i+32,name,16);if(r)return r; if(match(name,"d\0a\0t\0a\0.\0c\0p\0k\0",16)){
 off=le(e+8);n=le(e+16);if(le(e+12)||le(e+20)||off>size-l3-fd||n>size-l3-fd-off)return BAD;*base=l3+fd+off;*length=n;return 0;}}
 off=le(e+4);if(off==i)return BAD;i=off;}
 return MISSING;
}
/* CRI @UTF metadata. Column locations refer to the currently loaded table. */
typedef struct {uint32_t pos,type,storage,name;} Column;
typedef struct {uint32_t size,rows,strings,count,rowlen,ncols;Column cols[64];} Utf;
/* The table is immutable for an open archive; cache its parsed metadata. */
static PqAssets packet_owner;
static uint32_t packet_off,packet_valid;
static Utf packet_meta;
static uint32_t width(uint32_t t){static const uint8_t w[]={1,1,2,2,4,4,8,8,4,8,4,8};return t<sizeof(w)?w[t]:0;}
static const uint8_t *str(const Utf *u,uint32_t o){uint32_t i;if(o>=u->size-u->strings)return 0;for(i=u->strings+o;i<u->size;i++)if(!table[i])return table+u->strings+o;return 0;}
static uint32_t packet(PqAssets *a,uint32_t off,const char *magic,Utf *u){uint8_t h[16];uint32_t r,p,i,flag,w,row=0,n;
 if(packet_valid&&off==packet_off&&a->ctx==packet_owner.ctx&&a->read==packet_owner.read&&a->base==packet_owner.base&&a->size==packet_owner.size){
  return 0;
 }else{
 packet_valid=0;
 if(off>a->size||a->size-off<16)return BAD;
 r=a->read(a->ctx,a->base+off,h,16);if(r)return r;n=le(h+8);if(!match(h,magic,4)||le(h+12)||n<32||n>sizeof(table)||n>a->size-off-16)return BAD;
 r=a->read(a->ctx,a->base+off+16,table,n);if(r)return r;
 }
 if(!match(table,"@UTF",4)||be(table+4)>n-8)return BAD;
 u->size=be(table+4)+8;u->rows=be(table+8)+8;u->strings=be(table+12)+8;u->ncols=(uint32_t)table[24]<<8|table[25];u->rowlen=(uint32_t)table[26]<<8|table[27];u->count=be(table+28);
 if(u->rows<32||u->rows>u->strings||u->strings>u->size||u->ncols>64||!u->rowlen||u->count>0xfffffu)return BAD;
 if((uint64_t)u->count*u->rowlen>u->strings-u->rows)return BAD;
 p=32;
 for(i=0;i<u->ncols;i++){Column *c=&u->cols[i];if(p>u->rows||u->rows-p<5)return BAD;flag=table[p];c->type=flag&15;c->storage=flag&240;c->name=be(table+p+1);p+=5;w=width(c->type);if(!w||!str(u,c->name))return BAD;
 if(c->storage==0x30){c->pos=p;if(w>u->rows-p)return BAD;p+=w;}else if(c->storage==0x50){c->pos=row;row+=w;if(row>u->rowlen)return BAD;}else if(c->storage==0x10)c->pos=0;else return BAD;}
 packet_owner=*a;packet_off=off;packet_valid=1;
 return 0;
}
/* 0031BCB0..0031BD8C: odd leading column, then pairs, in original order.
 * Native descriptor names are adapted to validated on-disk string offsets. */
static const Column *column(const Utf *u,const char *name){uint32_t i=0;
 if(u->ncols&1u){if(eq(str(u,u->cols[0].name),name))return &u->cols[0];i=1;}
 for(;i<u->ncols;i+=2){if(eq(str(u,u->cols[i].name),name))return &u->cols[i];if(eq(str(u,u->cols[i+1].name),name))return &u->cols[i+1];}return 0;
}
static uint32_t colval(const Utf *u,const Column *c,uint32_t row,uint32_t *v){const uint8_t *p;uint32_t w;if(!c||row>=u->count||c->storage==0x10)return BAD;p=table+c->pos;if(c->storage==0x50)p=table+pq_cri_utf_row_offset(u->rows,u->rowlen,row,c->pos);w=width(c->type);if(w==8){if(be(p))return BAD;p+=4;w=4;}*v=pq_cri_utf_be32(p,w);return 0;}
static uint32_t val(const Utf *u,const char *name,uint32_t row,uint32_t *v){return colval(u,column(u,name),row,v);}
uint32_t pq_cpk_open(PqAssets *a,void *ctx,PqAssetRead rd,uint32_t size,uint32_t base){Utf *u=&packet_meta;uint32_t r,content,toc,count;packet_valid=0;a->ctx=ctx;a->read=rd;a->base=base;a->size=size;a->format=1;a->count=0;a->toc=0;a->origin=0;
 r=packet(a,0,"CPK ",u);if(r)return r;if(val(u,"ContentOffset",0,&content)||val(u,"TocOffset",0,&toc)||val(u,"Files",0,&count))return BAD;
 a->toc=toc;a->origin=content<toc?content:toc;r=packet(a,toc,"TOC ",u);if(r)return r;if(u->count!=count)return BAD;a->count=count;return 0;
}
uint32_t pq_cpk_find(const PqAssets *a,const char *name,PqAssetEntry *e){Utf *u=&packet_meta;uint32_t r,i,d,n,off,stored,decoded;const uint8_t *dir,*file;const char *p;const Column *dc,*nc;PqAssets copy=*a;
 r=packet(&copy,a->toc,"TOC ",u);if(r)return r;
 dc=column(u,"DirName");nc=column(u,"FileName");
 for(i=0;i<u->count;i++){if(colval(u,dc,i,&d)||colval(u,nc,i,&n))return BAD;dir=str(u,d);file=str(u,n);if(!dir||!file)return BAD;p=name;
 if(*dir&&!eq(dir,"<NULL>")){while(*dir&&*dir==(uint8_t)*p){dir++;p++;}if(*dir||*p!='/')continue;p++;}
 if(!eq(file,p))continue;
 if(val(u,"FileOffset",i,&off)||val(u,"FileSize",i,&stored)||val(u,"ExtractSize",i,&decoded))return BAD;
 if(a->origin>a->size||off>a->size-a->origin||stored>a->size-a->origin-off)return BAD;
 e->offset=off+a->origin;e->size=decoded;e->stored_size=stored;return 0;}
 return MISSING;
}
typedef struct{uint32_t pos,buf,bits;} Bits;
static uint32_t bits(Bits *b,uint32_t n,uint32_t *v){while(b->bits<n){if(b->pos<=16)return BAD;b->buf=(b->buf<<8)|compressed[--b->pos];b->bits+=8;}b->bits-=n;*v=(b->buf>>b->bits)&((1u<<n)-1u);b->buf&=(1u<<b->bits)-1u;return 0;}
uint32_t pq_cpk_read(const PqAssets *a,const PqAssetEntry *e,uint32_t offset,void *dst,uint32_t n){uint32_t r,i,j,x,len,d,stage;uint8_t *o=dst;Bits b={0,0,0};static const uint8_t widths[]={2,3,5,8};
 if(offset>e->size||n>e->size-offset||e->offset>a->size||e->stored_size>a->size-e->offset)return BAD;
 if(e->stored_size==e->size)return a->read(a->ctx,a->base+e->offset+offset,dst,n);
 /* Current caller requests whole compressed textures; uncompressed assets can stream ranges. */
 if(offset||n!=e->size||n<256||e->stored_size<272||e->stored_size>sizeof(compressed))return BAD;
 r=a->read(a->ctx,a->base+e->offset,compressed,e->stored_size);if(r)return r;
 if(!match(compressed,"CRILAYLA",8)||le(compressed+8)!=n-256)return BAD;
 i=le(compressed+12);if(i>e->stored_size-272)return BAD;b.pos=i+16;for(i=0;i<256;i++)o[i]=compressed[b.pos+i];
 j=n;while(j>256){if(bits(&b,1,&x))return BAD;if(!x){if(bits(&b,8,&x))return BAD;o[--j]=(uint8_t)x;continue;}
 if(bits(&b,13,&d))return BAD;
 d+=3;len=3;for(stage=0;stage<4;stage++){if(bits(&b,widths[stage],&x))return BAD;len+=x;if(x!=(1u<<widths[stage])-1u)break;}
 if(stage==4){do{if(bits(&b,8,&x)||len>n-x)return BAD;len+=x;}while(x==255);}
 if(len>j-256||d>n-j)return BAD;
 while(len--){--j;o[j]=o[j+d];}}
 return 0;}
