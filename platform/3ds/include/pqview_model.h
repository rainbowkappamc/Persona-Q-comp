#ifndef PQVIEW_MODEL_H
#define PQVIEW_MODEL_H
#include "pq_texture.h"
typedef struct {const uint8_t *data; uint32_t size;} ViewFile;
typedef struct {float x,y,z,nx,ny,nz,u,v;} ModelVertex;
typedef struct {uint32_t first,count,material;} ModelPart;
typedef struct {ModelVertex *vertices; uint32_t *indices; ModelPart *parts; uint8_t *rgba; uint32_t nv,ni,np,tw,th,models; char name[128];} ViewModel;
int view_model_open(ViewFile f,uint32_t model,ViewModel *out);
void view_model_free(ViewModel *m);
typedef struct {float yaw,pitch,pan_x,pan_y;} ViewCamera;
int view_model_render_camera(const ViewModel *m,uint32_t *pixels,uint32_t w,uint32_t h,ViewCamera camera,int all_parts);
int view_model_render(const ViewModel *m,uint32_t *pixels,uint32_t w,uint32_t h,float yaw,int all_parts);
#endif
