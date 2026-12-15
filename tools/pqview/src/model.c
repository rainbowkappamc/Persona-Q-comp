/* Validated desktop bridge: original ARM accessors in AsdGfxModel.c;
 * raw CGFX descriptor interpretation and PC preview are custom, not original GPU code. */
#include "pqview_model.h"
#include "pq_model.h"
#include <stddef.h>
#ifdef PQ_NATIVE
#include "pq_native_model_memory.h"
#elif defined(_WIN32)
extern void *malloc(size_t),*calloc(size_t,size_t),*memcpy(void*,const void*,size_t),*memset(void*,int,size_t);extern void free(void*);extern double sin(double),cos(double);
#else
#include <stdlib.h>
#include <string.h>
#include <math.h>
#endif
#ifdef PQ_NATIVE
#define MAXV 65536u
#define MAXI 393216u
#else
#define MAXV 1000000u
#define MAXI 6000000u
#endif
#define WADDR 0xfffffff0u
#define PACKADDR 0xfffffe00u
typedef struct {ViewFile f;uint32_t wrap;int bad;uint32_t result[3],packet[28];} Reader;
static int span(Reader*r,uint32_t p,uint32_t n){return p<=r->f.size&&n<=r->f.size-p;}
static uint32_t rd(void*ctx,uint32_t p,unsigned n){Reader*r=ctx;uint32_t v=0;if(p==WADDR&&n==4)return r->wrap;if(n>4||!span(r,p,n)){r->bad=1;return 0;}for(unsigned i=0;i<n;i++)v|=(uint32_t)r->f.data[p+i]<<(8*i);return v;}
static void wr(void *ctx,uint32_t p,unsigned n,uint32_t v){Reader*r=ctx;if(n==4 && (p==WADDR-12 || p==WADDR-8 || p==WADDR-4))r->result[(p-(WADDR-12))/4]=v;else if(n==4&&p>=PACKADDR&&p<PACKADDR+112u&&!(p&3u))r->packet[(p-PACKADDR)/4]=v;else r->bad=1;}
static uint32_t array_span(Reader*r,PqRuntime*rt,uint32_t object,void(*fn)(PqRuntime*,uint32_t,uint32_t),uint32_t *count){r->wrap=object;fn(rt,WADDR-8,WADDR);*count=(r->result[2]-r->result[1])/4;return r->result[1];}
static uint32_t u(Reader*r,uint32_t p){return rd(r,p,4);}
static uint32_t rel(Reader*r,uint32_t p){uint32_t v=u(r,p);int64_t a=(int64_t)p+(int32_t)v;if(!v)return 0;if(a<0||a>=r->f.size){r->bad=1;return 0;}return (uint32_t)a;}
static int magic(Reader*r,uint32_t p,const char*s){return span(r,p,4)&&r->f.data[p]==s[0]&&r->f.data[p+1]==s[1]&&r->f.data[p+2]==s[2]&&r->f.data[p+3]==s[3];}
static float fl(Reader*r,uint32_t p){union{uint32_t u;float f;}v;v.u=u(r,p);if((v.u&0x7f800000u)==0x7f800000u||v.f>1e8f||v.f< -1e8f){r->bad=1;return 0;}return v.f;}
static void put(uint8_t*p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
void view_model_free(ViewModel*m){free(m->vertices);free(m->indices);free(m->parts);free(m->rgba);
#ifdef PQ_NATIVE
 pq_model_memory_reset();
#endif
 memset(m,0,sizeof(*m));}
/* The sample has one texture; use existing GPU ETC software decoder with a
 * synthetic CTPK header, retaining original TXOB image bytes. */
static int texture(Reader*r,ViewModel*m){uint32_t dict=rel(r,0x28),t,w,h,fmt,n,p;uint8_t *ctpk;if(!dict||u(r,0x24)!=1)return 1;t=rel(r,dict+0x28);if(!magic(r,t+4,"TXOB")||u(r,t)!=0x20000011)return 1;w=u(r,t+0x18);h=u(r,t+0x1c);fmt=u(r,t+0x34);n=u(r,t+0x44);p=rel(r,t+0x48);if(!w||!h||w>2048||h>2048||(fmt!=12&&fmt!=13)||!span(r,p,n)||n>16*1024*1024)return 1;m->rgba=malloc((size_t)w*h*4);ctpk=calloc(1,64+n);if(!ctpk||!m->rgba){free(ctpk);return 0;}memcpy(ctpk,"CTPK",4);ctpk[4]=1;ctpk[6]=1;put(ctpk+8,64);put(ctpk+12,n);put(ctpk+36,n);put(ctpk+44,fmt);ctpk[48]=(uint8_t)w;ctpk[49]=(uint8_t)(w>>8);ctpk[50]=(uint8_t)h;ctpk[51]=(uint8_t)(h>>8);memcpy(ctpk+64,r->f.data+p,n);if(pq_texture_decode(ctpk,64+n,0,m->rgba,w*h*4)){free(ctpk);free(m->rgba);m->rgba=0;return 1;}free(ctpk);m->tw=w;m->th=h;return 1;}
static int append(Reader*r,ViewModel*m,uint32_t shape,uint32_t mat,PqRuntime*rt,int pass){uint32_t ac,vs=0,n,stride,bytes,base,dc,po=UINT32_MAX,no=UINT32_MAX,uo=UINT32_MAX,psn,psl,start=m->nv,first=m->ni;r->wrap=shape;array_span(r,rt,shape,pq_model_attribute_span,&ac);if(!ac||ac>32)return 0;for(uint32_t i=0;i<ac;i++){uint32_t a=pq_shape_attribute(rt,WADDR,i);if(u(r,a)==0x40000002){vs=a;break;}}if(!vs)return 0;bytes=u(r,vs+0x14);base=rel(r,vs+0x18);stride=u(r,vs+0x24);r->wrap=vs;dc=pq_model_descriptor_count(rt,WADDR);if(!stride||stride>512||bytes%stride||!span(r,base,bytes)||!dc||dc>32)return 0;n=bytes/stride;if(!n||n>MAXV-m->nv)return 0;for(uint32_t i=0;i<dc;i++){uint32_t a=pq_model_descriptor(rt,WADDR,i),usage=u(r,a+4),fmt=u(r,a+0x24),cnt=u(r,a+0x28),off=u(r,a+0x30);if(fmt==0x1406&&cnt<=4&&off<=stride&&cnt*4<=stride-off){if(usage==0&&cnt==3)po=off;if(usage==1&&cnt==3)no=off;if(usage==4&&cnt==2)uo=off;}}if(po==UINT32_MAX)return 0;if(pass)for(uint32_t i=0;i<n;i++){ModelVertex*v=m->vertices+start+i;uint32_t a=base+i*stride;v->x=fl(r,a+po);v->y=fl(r,a+po+4);v->z=fl(r,a+po+8);v->nx=no==UINT32_MAX?0:fl(r,a+no);v->ny=no==UINT32_MAX?0:fl(r,a+no+4);v->nz=no==UINT32_MAX?1:fl(r,a+no+8);v->u=uo==UINT32_MAX?0:fl(r,a+uo);v->v=uo==UINT32_MAX?0:fl(r,a+uo+4);}
 psl=array_span(r,rt,shape,pq_model_primitive_set_span,&psn);if(!psn||psn>256||!span(r,psl,psn*4))return 0;for(uint32_t j=0;j<psn;j++){uint32_t ps=rel(r,psl+j*4),pn,pl=array_span(r,rt,ps,pq_model_primitive_span,&pn);if(!pn||pn>256||!span(r,pl,pn*4))return 0;for(uint32_t k=0;k<pn;k++){uint32_t pr=rel(r,pl+k*4),fn,fs=array_span(r,rt,pr,pq_model_face_span,&fn);if(!fn||fn>256||!span(r,fs,fn*4))return 0;for(uint32_t l=0;l<fn;l++){uint32_t f=rel(r,fs+l*4),type=u(r,f),len=u(r,f+8),ib=rel(r,f+12),sz=type==0x1401?1:type==0x1403?2:0,c,mode,total;
 if(!sz||len%sz||!span(r,ib,len)||!pq_model_draw_packet(rt,PACKADDR,f,ib,0))return 0;
 c=r->packet[2];mode=r->packet[8];if(c!=len/sz)return 0;
 /* Original packet supplies primitive type and index count. Convert strip/fan
  * to triangle lists only for the custom preview/OBJ bridge. */
 if(mode==0x300u){if(c%3)return 0;total=c;}
 else if(mode==0x100u||mode==0x200u){if(c<3||c-2>(MAXI-m->ni)/3)return 0;total=(c-2)*3;}
 else return 0;
 if(total>MAXI-m->ni)return 0;
 for(uint32_t q=0;q<c;q++)if(rd(r,ib+q*sz,sz)>=n)return 0;
 if(pass){if(mode==0x300u){for(uint32_t q=0;q<c;q++)m->indices[m->ni+q]=start+rd(r,ib+q*sz,sz);}
 else for(uint32_t q=0;q<c-2;q++){uint32_t a=mode==0x200u?0:q,b=q+1,d=q+2;if(mode==0x100u&&(q&1u)){uint32_t tmp=a;a=b;b=tmp;}m->indices[m->ni+q*3]=start+rd(r,ib+a*sz,sz);m->indices[m->ni+q*3+1]=start+rd(r,ib+b*sz,sz);m->indices[m->ni+q*3+2]=start+rd(r,ib+d*sz,sz);}}
 m->ni+=total;}}}m->nv+=n;if(pass){m->parts[m->np].first=first;m->parts[m->np].count=m->ni-first;m->parts[m->np].material=mat;}m->np++;return !r->bad;}
int view_model_open(ViewFile f,uint32_t model,ViewModel*m){Reader r={f,0,0,{0,0,0},{0}};PqRuntime rt={&r,rd,wr,0};uint32_t root=0,c,cmdl,sc,mc,ml,name,nv,ni,np;memset(m,0,sizeof(*m));root=pq_model_container(&rt,0,0);if(r.bad)return 0;if(!magic(&r,root,"CGFX")||!span(&r,root,20)||rd(&r,root+4,2)!=0xfeff)return 0;r.f.data+=root;r.f.size-=root;c=u(&r,12);if(c<0x9c||c>r.f.size)return 0;r.f.size=c;r.wrap=0;c=pq_model_count(&rt,WADDR);if(!c||c>1024||model>=c)return 0;m->models=c;cmdl=pq_model_entry(&rt,WADDR,model);if(!magic(&r,cmdl+4,"CMDL"))goto fail;name=rel(&r,cmdl+12);for(unsigned i=0;i<127&&span(&r,name+i,1)&&r.f.data[name+i];i++)m->name[i]=(char)r.f.data[name+i];r.wrap=cmdl;sc=pq_model_shape_count(&rt,WADDR);ml=array_span(&r,&rt,cmdl,pq_model_mesh_span,&mc);if(!sc||sc>1024||!mc||mc>1024||!span(&r,ml,mc*4))goto fail;
 for(int pass=0;pass<2;pass++){for(uint32_t i=0;i<mc;i++){uint32_t me=rel(&r,ml+4*i),s=u(&r,me+0x18),mat=u(&r,me+0x1c),shape;r.wrap=cmdl;if(!magic(&r,me+4,"SOBJ")||s>=sc)goto fail;shape=pq_model_shape(&rt,WADDR,s);if(!magic(&r,shape+4,"SOBJ")||!append(&r,m,shape,mat,&rt,pass))goto fail;}if(!pass){nv=m->nv;ni=m->ni;np=m->np;m->vertices=malloc((size_t)nv*sizeof(ModelVertex));m->indices=malloc((size_t)ni*4);m->parts=malloc((size_t)np*sizeof(ModelPart));if(!m->vertices||!m->indices||!m->parts)goto fail;m->nv=m->ni=m->np=0;}}
 if(!texture(&r,m)||r.bad)goto fail;
 return 1;
 fail:view_model_free(m);return 0;}
/* Orthographic textured z-buffer preview (Windows/host), not PICA emulation.
 * Raw bind-space mesh vertices; original material/shader/animation state not executed. */
typedef struct {float x,y,z,u,v;} PV;
static float edge(float ax,float ay,float bx,float by,float x,float y){return (x-ax)*(by-ay)-(y-ay)*(bx-ax);}
static int clipi(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static int selected(const ViewModel*m,uint32_t j,int all){return all||m->np!=5||m->name[0]!='p'||m->name[1]!='c'||m->name[2]!='0'||m->name[3]!='0'||m->name[4]!='1'||m->parts[j].material==0||m->parts[j].material==2||m->parts[j].material==3;}
int view_model_render_camera(const ViewModel*m,uint32_t*pix,uint32_t w,uint32_t h,ViewCamera camera,int all){
 float *depth;PV*p;float lo[3]={1e20f,1e20f,1e20f},hi[3]={-1e20f,-1e20f,-1e20f},cx,cy,cz,radius2=0,scale,c=(float)cos(camera.yaw),s=(float)sin(camera.yaw),cp=(float)cos(camera.pitch),sp=(float)sin(camera.pitch);
 if(!m->nv||!w||!h||w>2048||h>2048)return 0;
 /* Object-space bounds, independent of orientation and mesh visibility. */
 for(uint32_t i=0;i<m->nv;i++){ModelVertex v=m->vertices[i];float q[3]={v.x,v.y,v.z};for(int k=0;k<3;k++){if(q[k]<lo[k])lo[k]=q[k];if(q[k]>hi[k])hi[k]=q[k];}}
 cx=(lo[0]+hi[0])*0.5f;cy=(lo[1]+hi[1])*0.5f;cz=(lo[2]+hi[2])*0.5f;
 for(uint32_t i=0;i<m->nv;i++){ModelVertex v=m->vertices[i];float x=v.x-cx,y=v.y-cy,z=v.z-cz,d=x*x+y*y+z*z;if(d>radius2)radius2=d;}
 if(radius2<=0)return 0;
#if defined(_WIN32) && !defined(PQ_NATIVE)
 /* Positive finite radius: hardware SSE2 square root, no CRT import. */
 double radius=(double)radius2;
 __asm__("sqrtsd %1,%0":"=x"(radius):"x"(radius));
 scale=(float)(w<h?w:h)*0.44f/(float)radius;
#else
 scale=(float)(w<h?w:h)*0.44f/(float)sqrt(radius2);
#endif
 #ifdef PQ_NATIVE
 uint32_t mark=pq_model_memory_mark();
#endif
 depth=malloc((size_t)w*h*4);p=malloc((size_t)m->nv*sizeof(PV));if(!depth||!p){free(depth);free(p);
#ifdef PQ_NATIVE
 pq_model_memory_rewind(mark);
#endif
 return 0;}
 for(uint32_t i=0;i<w*h;i++){pix[i]=0x0036383e;depth[i]=-1e20f;}
 for(uint32_t i=0;i<m->nv;i++){ModelVertex v=m->vertices[i];float x=v.x-cx,y=v.y-cy,z=v.z-cz,rx=x*c-z*s,rz=x*s+z*c,ry=y*cp-rz*sp;p[i]=(PV){rx*scale+w*0.5f+camera.pan_x,-ry*scale+h*0.5f+camera.pan_y,y*sp+rz*cp,v.u,v.v};}

 for(uint32_t j=0;j<m->np;j++)if(selected(m,j,all))for(uint32_t i=m->parts[j].first;i<m->parts[j].first+m->parts[j].count;i+=3){PV a=p[m->indices[i]],b=p[m->indices[i+1]],d=p[m->indices[i+2]];float ar=edge(a.x,a.y,b.x,b.y,d.x,d.y),xl=a.x<b.x?a.x:b.x,xh=a.x>b.x?a.x:b.x,yl=a.y<b.y?a.y:b.y,yh=a.y>b.y?a.y:b.y;if(ar<1e-6f&&ar> -1e-6f)continue;float inv=1.0f/ar;if(d.x<xl)xl=d.x;if(d.x>xh)xh=d.x;if(d.y<yl)yl=d.y;if(d.y>yh)yh=d.y;for(int y=clipi((int)yl,0,(int)h-1);y<=clipi((int)yh+1,0,(int)h-1);y++)for(int x=clipi((int)xl,0,(int)w-1);x<=clipi((int)xh+1,0,(int)w-1);x++){float aa=edge(b.x,b.y,d.x,d.y,x+.5f,y+.5f)*inv,bb=edge(d.x,d.y,a.x,a.y,x+.5f,y+.5f)*inv,cc=1-aa-bb,z;uint32_t k=(uint32_t)y*w+(uint32_t)x,col=0x00b4b8c1;if(aa<0||bb<0||cc<0)continue;z=aa*a.z+bb*b.z+cc*d.z;if(z<depth[k])continue;if(m->rgba){float u=aa*a.u+bb*b.u+cc*d.u,v=aa*a.v+bb*b.v+cc*d.v;int tx=clipi((int)(u*m->tw),0,(int)m->tw-1),ty=clipi((int)((1-v)*m->th),0,(int)m->th-1);uint8_t*t=m->rgba+4*((uint32_t)ty*m->tw+(uint32_t)tx);if(t[3]<128)continue;col=(uint32_t)t[0]<<16|(uint32_t)t[1]<<8|t[2];}else{float shade=ar>0?0.85f:0.6f;col=(uint32_t)(180*shade)*0x010101u;}depth[k]=z;pix[k]=col;}}
 free(depth);free(p);
#ifdef PQ_NATIVE
 pq_model_memory_rewind(mark);
#endif
 return 1;}

int view_model_render(const ViewModel*m,uint32_t*p,uint32_t w,uint32_t h,float yaw,int all){ViewCamera camera={yaw,0,0,0};return view_model_render_camera(m,p,w,h,camera,all);}
