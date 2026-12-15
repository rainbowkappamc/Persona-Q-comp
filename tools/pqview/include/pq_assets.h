#ifndef PQ_ASSETS_H
#define PQ_ASSETS_H
#include <stdint.h>
#define PQ_ASSET_NAME 120u
#define PQ_ASSET_RECORD 128u
/* All asset offsets and sizes are little endian, 32-bit. No native struct serialization. */
typedef uint32_t (*PqAssetRead)(void *ctx, uint32_t offset, void *dst, uint32_t bytes);
typedef struct { void *ctx; PqAssetRead read; uint32_t size, count, base, format, toc, origin; } PqAssets;
typedef struct { uint32_t offset, size, stored_size; } PqAssetEntry;
uint32_t pq_assets_open(PqAssets *a, void *ctx, PqAssetRead read, uint32_t size);
uint32_t pq_assets_find(const PqAssets *a, const char *name, PqAssetEntry *entry);
uint32_t pq_assets_read(const PqAssets *a, const PqAssetEntry *entry, uint32_t offset, void *dst, uint32_t bytes);
/* ASCII path of the launched 3DSX (sdmc:/... or /...), or installed-CIA fallback. */
uint32_t pq_assets_path(char *out, uint32_t capacity, const char *argv0);
uint32_t pq_romfs_cpk(void *ctx,PqAssetRead rd,uint32_t size,uint32_t *base,uint32_t *length);
uint32_t pq_cpk_open(PqAssets *a,void *ctx,PqAssetRead rd,uint32_t size,uint32_t base);
uint32_t pq_cpk_find(const PqAssets *a,const char *name,PqAssetEntry *e);
uint32_t pq_cpk_read(const PqAssets *a,const PqAssetEntry *e,uint32_t offset,void *dst,uint32_t n);
#endif
