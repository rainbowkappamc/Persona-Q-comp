/* Standalone command dispatcher; add future formats to routes[]. */
#include "pqview_core.h"
#include "pqview_convert.h"
#include "pqview_model.h"
#include <stddef.h>
#ifdef _WIN32
typedef struct PQ_FILE FILE;
extern FILE *fopen(const char*,const char*);extern int fclose(FILE*),fseek(FILE*,long,int),remove(const char*);extern long ftell(FILE*);extern size_t fread(void*,size_t,size_t,FILE*),fwrite(const void*,size_t,size_t,FILE*),strlen(const char*);extern void *malloc(size_t),*memcpy(void*,const void*,size_t);extern void free(void*);extern int printf(const char*,...),puts(const char*),fprintf(FILE*,const char*,...);
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
#define LIMIT (256u*1024u*1024u)
static int eq(const char*a,const char*b){while(*a&&*b){int x=(unsigned char)*a++,y=(unsigned char)*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;}return *a==*b;}
static const char* extension(const char*p){const char *e="";for(;*p;p++){if(*p=='/'||*p=='\\')e="";else if(*p=='.')e=p;}return e;}
static int listed(const char *s,const char *list){while(*list){const char *p=s,*q=list;while(*p&&*q&&*q!=';'){int a=*p++,b=*q++;if(a>='A'&&a<='Z')a+=32;if(a!=b)break;if(!*p&&(!*q||*q==';'))return 1;}while(*list&&*list!=';')list++;if(*list)list++;}return 0;}
static int number(const char*s,uint32_t*n){uint32_t v=0;if(!*s)return 0;while(*s){unsigned x=(unsigned char)*s++-'0';if(x>9||v>(UINT32_MAX-x)/10)return 0;v=v*10+x;}*n=v;return 1;}
static int fail(const char*s){printf("Error: %s\n",s);return 1;}
static int read_file(const char*p,ViewFile*f){FILE*h=fopen(p,"rb");long n;uint8_t*b;if(!h)return 0;if(fseek(h,0,2)||(n=ftell(h))<4||(unsigned long)n>LIMIT||fseek(h,0,0)){fclose(h);return 0;}b=malloc((size_t)n);if(!b||fread(b,1,(size_t)n,h)!=(size_t)n){free(b);fclose(h);return 0;}fclose(h);f->data=b;f->size=(uint32_t)n;return 1;}
static void le16(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void le32(uint8_t*p,uint32_t v){le16(p,v);le16(p+2,v>>16);}
static void be32(uint8_t*p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static int write_bytes(FILE*f,const void*p,size_t n){return fwrite(p,1,n,f)==n;}
static uint32_t crc32(uint32_t c,const uint8_t*p,size_t n){while(n--){c^=*p++;for(int j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c;}
static int chunk(FILE*f,const char*type,const uint8_t*p,uint32_t n){uint8_t h[8],c[4];be32(h,n);memcpy(h+4,type,4);be32(c,~crc32(crc32(~0u,h+4,4),p,n));return write_bytes(f,h,8)&&(!n||write_bytes(f,p,n))&&write_bytes(f,c,4);}
/* PNG RGBA8 with filter 0 and standards-compliant stored DEFLATE blocks. */
static int png(FILE*f,const uint8_t*p,uint32_t w,uint32_t h){const uint8_t sig[]={137,80,78,71,13,10,26,10};uint8_t ih[13]={0},*z;uint32_t stride=w*4+1,n=stride*h,blocks=(n+65534)/65535,len=n+blocks*5+6,pos=2,i=0,a=1,b=0;int ok;z=malloc(len);if(!z)return 0;z[0]=0x78;z[1]=1;while(i<n){uint32_t k=n-i;if(k>65535)k=65535;z[pos++]=(uint8_t)(i+k==n);le16(z+pos,k);le16(z+pos+2,~k);pos+=4;for(uint32_t j=0;j<k;j++,i++){uint32_t x=i%stride;uint8_t v=x?p[(i/stride)*(stride-1)+x-1]:0;z[pos++]=v;a=(a+v)%65521;b=(b+a)%65521;}}be32(z+pos,(b<<16)|a);pos+=4;be32(ih,w);be32(ih+4,h);ih[8]=8;ih[9]=6;ok=pos==len&&write_bytes(f,sig,8)&&chunk(f,"IHDR",ih,13)&&chunk(f,"IDAT",z,len)&&chunk(f,"IEND",NULL,0);free(z);return ok;}
/* WAV PCM16; smpl loop end is inclusive, ADX loop end is exclusive. */
static int wave(FILE*f,const PqAdx*a,const int16_t*p){uint8_t hdr[44]={0},smpl[68]={0};uint32_t bytes=a->samples*a->channels*2,loop=a->loop_end>a->loop_start&&a->loop_end<=a->samples;memcpy(hdr,"RIFF",4);le32(hdr+4,36+bytes+(loop?68:0));memcpy(hdr+8,"WAVEfmt ",8);le32(hdr+16,16);le16(hdr+20,1);le16(hdr+22,a->channels);le32(hdr+24,a->rate);le32(hdr+28,a->rate*a->channels*2);le16(hdr+32,a->channels*2);le16(hdr+34,16);memcpy(hdr+36,"data",4);le32(hdr+40,bytes);if(!write_bytes(f,hdr,44)||!write_bytes(f,p,bytes))return 0;if(loop){memcpy(smpl,"smpl",4);le32(smpl+4,60);le32(smpl+16,1000000000u/a->rate);le32(smpl+20,60);le32(smpl+36,1);le32(smpl+52,a->loop_start);le32(smpl+56,a->loop_end-1);if(!write_bytes(f,smpl,68))return 0;}return 1;}
typedef int (*Exporter)(ViewFile,const char*,uint32_t);
static int export_png(ViewFile f,const char*out,uint32_t idx){PqTextureInfo t;uint8_t*p;FILE*h;int ok;if(view_texture(f,idx,&t,NULL,0))return fail("invalid or unsupported CTPK texture entry");p=malloc((size_t)t.width*t.height*4);if(!p||view_texture(f,idx,&t,p,t.width*t.height*4)){free(p);return fail("texture decode failed");}h=fopen(out,"wb");if(!h){free(p);return fail("cannot open output");}ok=png(h,p,t.width,t.height);if(fclose(h))ok=0;free(p);if(!ok){remove(out);return fail("PNG write failed");}printf("PNG: %u x %u, texture %u\n",t.width,t.height,idx);return 0;}
static int export_wav(ViewFile f,const char*out,uint32_t idx){PqAdx a;int16_t*p;FILE*h;int ok;uint32_t n;(void)idx;if(view_adx(f,&a,NULL,0)||!a.channels||a.samples>LIMIT/2/a.channels)return fail("invalid, unsupported or oversized ADX");n=a.samples*a.channels;p=malloc((size_t)n*2);if(!p||view_adx(f,&a,p,n)){free(p);return fail("ADX decode failed");}h=fopen(out,"wb");if(!h){free(p);return fail("cannot open output");}ok=wave(h,&a,p);if(fclose(h))ok=0;free(p);if(!ok){remove(out);return fail("WAV write failed");}printf("WAV: %u Hz, %u channels, %u frames\n",a.rate,a.channels,a.samples);return 0;}
/* OBJ contains all original mesh indices, positions, normals and UVs.
 * Embedded texture can be exported independently with model-texture command. */
static int export_obj(ViewFile f,const char*out,uint32_t idx){ViewModel m;FILE*h;int ok=1;if(!view_model_open(f,idx,&m))return fail("unsupported or invalid model layout");h=fopen(out,"wb");if(!h){view_model_free(&m);return fail("cannot open OBJ output");}ok=fprintf(h,"# PQView raw bind-space export\n")>=0;for(uint32_t i=0;ok&&i<m.nv;i++){ModelVertex v=m.vertices[i];ok=fprintf(h,"v %.9g %.9g %.9g\nvt %.9g %.9g\nvn %.9g %.9g %.9g\n",v.x,v.y,v.z,v.u,v.v,v.nx,v.ny,v.nz)>=0;}for(uint32_t j=0;ok&&j<m.np;j++){ok=fprintf(h,"g mesh_%u_material_%u\n",j,m.parts[j].material)>=0;for(uint32_t i=m.parts[j].first;ok&&i<m.parts[j].first+m.parts[j].count;i+=3){uint32_t a=m.indices[i]+1,b=m.indices[i+1]+1,c=m.indices[i+2]+1;ok=fprintf(h,"f %u/%u/%u %u/%u/%u %u/%u/%u\n",a,a,a,b,b,b,c,c,c)>=0;}}if(fclose(h))ok=0;printf("OBJ: %u vertices, %u triangles, %u meshes\n",m.nv,m.ni/3,m.np);view_model_free(&m);if(!ok){remove(out);return fail("OBJ write failed");}return 0;}
static int export_model_png(ViewFile f,const char*out,uint32_t idx){ViewModel m;FILE*h;int ok;if(!view_model_open(f,idx,&m))return fail("unsupported model");if(!m.rgba){view_model_free(&m);return fail("no supported embedded texture");}h=fopen(out,"wb");if(!h){view_model_free(&m);return fail("cannot open output");}ok=png(h,m.rgba,m.tw,m.th);if(fclose(h))ok=0;view_model_free(&m);if(!ok){remove(out);return fail("PNG write failed");}return 0;}
typedef struct {const char *input_exts,*output_ext,*encode_mode;Exporter export_file;} Route;
static const Route model_png_route={".bam;.bcmdl;.cgfx",".png",NULL,export_model_png};
static const Route routes[]={
 {".ctpk",".png",NULL,export_png},
 {".bam;.bcmdl;.cgfx",".obj",NULL,export_obj},
 {".adx",".wav",NULL,export_wav},
 {".png;.jpg;.jpeg;.bmp;.gif;.tif;.tiff;.webp;.pam",".ctpk","--image",NULL},
 {".wav;.mp3;.ogg;.flac;.m4a;.aac;.opus;.aiff;.wma",".adx","--audio",NULL}
};
void pq_convert_help(void){puts("PQView - Persona Q asset viewer / converter\nOpen GUI: pqview [FILE]\nConvert: pqview convert INPUT [OUTPUT | -o OUTPUT] [options]\n  CTPK -> PNG  (RGBA, --texture-index N, default 0)\n  BAM / BCMDL / CGFX -> OBJ or PNG atlas (--model-index N)\n  ADX  -> WAV  (PCM16, original rate/channels, smpl loop)\n  Image -> CTPK  (--size WxH, --etc1, --etc1a4)\n  Audio -> ADX  (--mono, --stereo, --loop-start N, --loop-end N, --no-loop)\n  --force permits replacing existing output; --ffmpeg PATH for optional import fallback.\n  Omit OUTPUT to save beside input with the new extension.\n  Examples: pqview convert image.png image.ctpk --size 256x128\n            pqview convert music.adx music.wav");}
int pq_convert_main(int argc,char**argv){const char*in,*out=NULL,*ex;const Route*r=NULL;char*generated=NULL;char**pass;int n=1,force=0,idxset=0,rc=1;uint32_t idx=0;ViewFile f={0};FILE*existing;
 if(argc<2||eq(argv[1],"--help")||eq(argv[1],"-h")){pq_convert_help();return argc<2?1:0;}
 in=argv[1];ex=extension(in);for(size_t i=0;i<sizeof(routes)/sizeof(routes[0]);i++)if(listed(ex,routes[i].input_exts)){r=&routes[i];break;}
 if(!r)return fail("unsupported input extension (see --help)");
 pass=malloc(((size_t)argc+6)*sizeof(*pass));if(!pass)return fail("out of memory");pass[0]=argv[0];
 for(int i=2;i<argc;i++){char*s=argv[i];if(eq(s,"--help")||eq(s,"-h")){pq_convert_help();rc=0;goto done;}if(eq(s,"-o")||eq(s,"--output")){if(out||++i>=argc)goto bad;out=argv[i];}else if(eq(s,"--force")){force=1;pass[n++]=s;}else if((eq(s,"--texture-index")||eq(s,"--model-index"))){if(idxset||++i>=argc||!number(argv[i],&idx))goto bad;idxset=1;}else if(eq(s,"--size")||eq(s,"--loop-start")||eq(s,"--loop-end")||eq(s,"--ffmpeg")){if(!r->encode_mode||++i>=argc)goto bad;pass[n++]=s;pass[n++]=argv[i];}else if(s[0]=='-'){if(!r->encode_mode||!(eq(s,"--etc1")||eq(s,"--etc1a4")||eq(s,"--mono")||eq(s,"--stereo")||eq(s,"--no-loop")))goto bad;pass[n++]=s;}else{if(out)goto bad;out=s;}}
 if(r->export_file==export_obj&&out&&eq(extension(out),".png"))r=&model_png_route;
 if(idxset&&r->export_file!=export_png&&r->export_file!=export_obj&&r->export_file!=export_model_png)goto bad;
 if(!out){size_t l=strlen(in)-strlen(ex),s=strlen(r->output_ext)+1;generated=malloc(l+s);if(!generated){rc=fail("out of memory");goto done;}memcpy(generated,in,l);memcpy(generated+l,r->output_ext,s);out=generated;}
 if(!eq(extension(out),r->output_ext)||eq(in,out)){rc=fail("output extension does not match conversion route");goto done;}
 existing=fopen(out,"rb");if(existing){fclose(existing);if(!force){rc=fail("output exists; use --force to replace it");goto done;}}
 if(r->encode_mode){pass[n++]=(char*)in;pass[n++]=(char*)r->encode_mode;pass[n++]="-o";pass[n++]=(char*)out;pass[n]=NULL;rc=pq_encode_main(n,pass);}
 else{if(!read_file(in,&f)){rc=fail("cannot read input");goto done;}rc=r->export_file(f,out,idx);if(!rc)printf("Saved: %s\n",out);}
 goto done;
 bad:rc=fail("invalid conversion arguments (see --help)");
 done:free((void*)f.data);free(generated);free(pass);return rc;
}
