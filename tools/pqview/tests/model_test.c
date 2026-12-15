#include "pqview_model.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){FILE*f;long n;uint8_t*b;ViewModel m;uint32_t*p;if(argc<3)return 2;f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);n=ftell(f);rewind(f);b=malloc(n);if(fread(b,1,n,f)!=(size_t)n)return 2;fclose(f);if(!view_model_open((ViewFile){b,(uint32_t)n},0,&m)){puts("parse failed");return 1;}printf("%s: %u vertices, %u triangles, %u parts, texture %ux%u\n",m.name,m.nv,m.ni/3,m.np,m.tw,m.th);p=malloc(512*512*4);if(!view_model_render(&m,p,512,512,argc>3?(float)atof(argv[3]):0,0))return 1;f=fopen(argv[2],"wb");fprintf(f,"P6\n512 512\n255\n");for(int i=0;i<512*512;i++){fputc(p[i]>>16,f);fputc(p[i]>>8,f);fputc(p[i],f);}fclose(f);free(p);view_model_free(&m);free(b);return 0;}
