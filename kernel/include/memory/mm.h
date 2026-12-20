#ifndef __MERCURY__MEMORY__MM_H
#define __MERCURY__MEMORY__MM_H

#include <memory/paging.h>

typedef enum
{
	MM_KERNEL = 1
} MM_FLAGS;

typedef struct MemoryRegion
{
	void* start;
	size_t size;
	struct MemoryRegion* next;
} MemoryRegion;

typedef struct
{
	PageDirectory* pd;
	MemoryRegion* regions;
	uint32_t flags;
} MM;

MM* mm_create(uint32_t flags);
void mm_destory(MM* mm);

#endif
