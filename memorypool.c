#include"memorypool.h"
#include<assert.h>
#include<string.h>
#include<stdlib.h>
typedef struct _block_t block_t;
typedef struct _freehunk_t freehunk_t;
struct _block_t{
	void *data;
	size_t pos;
	block_t* next;
};
struct _freehunk_t{
	freehunk_t *next;
};
struct _memorypool_t{
	block_t *head;
	freehunk_t *freehunks;
	size_t blocksize;
	size_t hunklength;
	size_t allocedsize;
};
static void _block_create(memorypool_t *pool){
	block_t *newblock=malloc(sizeof(block_t));
	assert(newblock!=NULL);
	newblock->data=malloc(newblock->pos=pool->blocksize);
	assert(newblock->data!=NULL);
	newblock->next=pool->head;
	pool->head=newblock;
	pool->allocedsize+=pool->blocksize+sizeof(block_t);
}
static void _block_release(memorypool_t *pool){
	block_t *block=pool->head;
	pool->head=block->next;
	free(block->data);
	free(block);
}
memorypool_t *memorypool_create(size_t hunklength,size_t numhunks){
	memorypool_t *pool=malloc(sizeof(memorypool_t));
	assert(pool!=NULL);
	assert(sizeof(freehunk_t *)<=hunklength);
	assert(0<numhunks);
	pool->head=NULL;
	pool->freehunks=NULL;
	pool->blocksize=hunklength*numhunks;
	pool->hunklength=hunklength;
	pool->allocedsize=0;
	_block_create(pool);
	return pool;
}
void memorypool_release(memorypool_t *pool){
	assert(pool!=NULL);
	do{
		_block_release(pool);
	}while(pool->head!=NULL);
	free(pool);
}
size_t memorypool_allocedsize(memorypool_t *pool){
	return pool->allocedsize;
}
static inline void *_memorypool_alloc(memorypool_t *pool){
	void *data;
	if(pool->freehunks!=NULL){
		data=pool->freehunks;
		pool->freehunks=pool->freehunks->next;
	}
	else{
		pool->head->pos-=pool->hunklength;
		data=((char *)pool->head->data)+pool->head->pos;
		if(pool->head->pos==0)
			_block_create(pool);
	}
	return data;
}
static inline void _memorypool_dealloc(memorypool_t *pool,void *data){
	freehunk_t *freehunk=(freehunk_t *)data;
	freehunk->next=pool->freehunks;
	pool->freehunks=freehunk;
}
void *memorypool_malloc(memorypool_t *pool){
	return _memorypool_alloc(pool);
}
void *memorypool_calloc(memorypool_t *pool){
	return memset(_memorypool_alloc(pool),pool->hunklength,0);
}
void memorypool_free(memorypool_t* pool,void* data){
	_memorypool_dealloc(pool,data);
}