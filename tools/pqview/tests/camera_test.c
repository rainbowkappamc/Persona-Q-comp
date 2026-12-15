#include "pqview_model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 512
#define BG 0x0036383eu
static uint32_t a[W*W],b[W*W],c[W*W];
int main(int argc,char**argv){
 FILE*f;long n;uint8_t*bytes;ViewModel m;unsigned count=0,diff=0,shift=0;
 if(argc!=2||!(f=fopen(argv[1],"rb")))return 2;
 fseek(f,0,SEEK_END);n=ftell(f);rewind(f);bytes=malloc(n);if(!bytes||fread(bytes,1,n,f)!=(size_t)n)return 2;fclose(f);
 if(!view_model_open((ViewFile){bytes,(uint32_t)n},0,&m))return 1;
 if(!view_model_render_camera(&m,a,W,W,(ViewCamera){0,0,0,0},0)||!view_model_render_camera(&m,b,W,W,(ViewCamera){0.65f,0.45f,0,0},0)||!view_model_render_camera(&m,c,W,W,(ViewCamera){0,0,16,12},0))return 1;
 for(int y=0;y<W;y++)for(int x=0;x<W;x++){int i=y*W+x;if(a[i]!=BG)count++;if(a[i]!=b[i])diff++;if(x>=16&&y>=12&&a[(y-12)*W+x-16]!=c[i])shift++;}
 printf("Yu: %u vertices, %u triangles; %u non-background pixels; %u orbit changed pixels; %u shifted-pixel differences\n",m.nv,m.ni/3,count,diff,shift);
 if(count<1000||diff<1000||shift>count/100)return 1;
 if(!view_model_render_camera(&m,b,W,W,(ViewCamera){0,0,0,0},0)||memcmp(a,b,sizeof(a)))return 1;
 puts("Reset reproduces original camera byte-for-byte.");view_model_free(&m);free(bytes);return 0;
}
