#include "pq_assets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { unsigned char b[4*1024*1024]; uint32_t size; } Memory;
static uint32_t read_mem(void *ctx,uint32_t off,void *dst,uint32_t n) {
    Memory *m=ctx;
    if(off>m->size || n>m->size-off) return 1;
    memcpy(dst,m->b+off,n);return 0;
}
int main(int argc,char **argv) {
    static Memory m; PqAssets a; PqAssetEntry e; char path[1040],s[4]; FILE *f;
    assert(argc==2); f=fopen(argv[1],"rb");assert(f);m.size=(uint32_t)fread(m.b,1,sizeof(m.b),f);assert(feof(f));fclose(f);
    assert(!pq_assets_open(&a,&m,read_mem,m.size)); assert(a.count>=1);
    assert(!pq_assets_find(&a,"boot.bin",&e));assert(e.size==4);
    assert(!pq_assets_read(&a,&e,0,s,4));assert(!memcmp(s,"PQOK",4));
    assert(!pq_assets_read(&a,&e,1,s,2));assert(!memcmp(s,"QO",2));
    assert(pq_assets_read(&a,&e,3,s,2));assert(pq_assets_find(&a,"not_present",&e));
    assert(!pq_assets_path(path,sizeof(path),"sdmc:/3ds/test/renamed.3dsx"));assert(!strcmp(path,"/3ds/test/pq_boot.assets"));
    assert(!pq_assets_path(path,sizeof(path),"/boot.3dsx"));assert(!strcmp(path,"/pq_boot.assets"));
    assert(!pq_assets_path(path,sizeof(path),0));assert(!strcmp(path,"/3ds/pq_boot/pq_boot.assets"));
    assert(pq_assets_path(path,5,0));assert(pq_assets_path(path,sizeof(path),"sdmc:/3ds/test/"));
    assert(pq_assets_open(&a,&m,read_mem,m.size-1));m.b[0]='X';assert(pq_assets_open(&a,&m,read_mem,m.size));
    puts("assets: PASS");return 0;
}
