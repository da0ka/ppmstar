#ifndef _MEMORYPOOL_H_
#define _MEMORYPOOL_H_
#include <stdio.h>
typedef struct _memorypool_t memorypool_t;
extern memorypool_t *memorypool_create(size_t hunklength,size_t numhunks);
extern void memorypool_release(memorypool_t *pool);
extern size_t memorypool_allocedsize(memorypool_t *pool);
extern void *memorypool_malloc(memorypool_t *pool);
extern void *memorypool_calloc(memorypool_t *pool);
extern void memorypool_free(memorypool_t* pool,void* data);
#endif