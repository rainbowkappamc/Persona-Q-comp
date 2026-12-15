/* Test the shared loader's preview-only topology bridge with a local Yu BAM.
 * All retail bytes are supplied by the user; mutations are synthetic tests. */
#include "pqview_model.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t word(const uint8_t *b,uint32_t p){return (uint32_t)b[p]|(uint32_t)b[p+1]<<8|(uint32_t)b[p+2]<<16|(uint32_t)b[p+3]<<24;}
static uint32_t rel(const uint8_t *b,uint32_t p){return p+word(b,p);}
int main(int argc,char **argv){
 FILE*f;long length;uint8_t *b,*g;ViewModel original,changed;uint32_t cg,cmdl,mesh,shape,ps,pr,face,count;
 if(argc!=2||!(f=fopen(argv[1],"rb")))return 2;
 fseek(f,0,SEEK_END);length=ftell(f);rewind(f);if(length<=0||length>0x200000)return 2;
 b=malloc((size_t)length);assert(b&&fread(b,1,length,f)==(size_t)length);fclose(f);
 assert(!memcmp(b,"ATBC",4));cg=word(b,0x14)+128;assert(cg<(uint32_t)length);g=b+cg;
 assert(view_model_open((ViewFile){b,(uint32_t)length},0,&original));
 assert(original.nv==2015&&original.ni==7857&&original.np==5);
 cmdl=rel(g,rel(g,0x20)+0x28);mesh=rel(g,rel(g,cmdl+0xb8));shape=rel(g,rel(g,cmdl+0xc8)+4*word(g,mesh+0x18));
 ps=rel(g,rel(g,shape+0x30));pr=rel(g,rel(g,ps+0x10));face=rel(g,rel(g,pr+4));
 count=word(g,face+8)/(word(g,face)==0x1403?2:1);assert(count>=6&&count%3==0&&g[face+4]==0);
 for(unsigned mode=1;mode<=2;mode++){
  g[face+4]=(uint8_t)mode;assert(view_model_open((ViewFile){b,(uint32_t)length},0,&changed));
  assert(changed.nv==original.nv&&changed.ni==original.ni-count+(count-2)*3);
  for(uint32_t i=0;i<count-2;i++){
   uint32_t a=mode==2?0:i,bidx=i+1;
   if(mode==1&&(i&1u)){uint32_t t=a;a=bidx;bidx=t;}
   assert(changed.indices[i*3]==original.indices[a]);
   assert(changed.indices[i*3+1]==original.indices[bidx]);
   assert(changed.indices[i*3+2]==original.indices[i+2]);
  }
  view_model_free(&changed);
 }
 g[face+4]=3;assert(!view_model_open((ViewFile){b,(uint32_t)length},0,&changed));
 view_model_free(&original);free(b);puts("Yu triangle list; synthetic strip/fan expansion; unknown mode rejection: PASS");return 0;
}
