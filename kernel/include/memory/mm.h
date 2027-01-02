#ifndef __MERCURY__MEMORY__MM_H
#define __MERCURY__MEMORY__MM_H

#include <memory/paging.h>

typedef enum
{
	MM_KERNEL = 0x01
} MM_FLAGS;

typedef enum
{
	REGION_ALLOCATED_VPAGE 	= 0x01,
	REGION_ALLOCATED_PPAGE 	= 0x02,
	REGION_MAPPING 		= 0x04,
	REGION_KERNEL 		= 0x08,
	REGION_COW 		= 0x10,
	REGION_STACK 		= 0x20
} REGION_FLAGS;

typedef struct MemoryRegion
{
	void* start;
	size_t size;
	uint32_t flags;
	struct MemoryRegion* next;
} MemoryRegion;

typedef struct
{
	PML4T* pml4t;
	MemoryRegion* regions;
	uint32_t flags;
	uint64_t mmap_cursor;
	uint32_t refcount;
} MM;

MM* mm_create(uint32_t flags);
void mm_destroy(MM* mm);

void* mm_alloc_page(MM* mm, void* virt, uint32_t page_flags, uint32_t region_flags);
void* mm_alloc_pages(MM* mm, void* virt, size_t num_pages, uint32_t page_flags, uint32_t region_flags);

void mm_free_page(MM* mm, void* virt);
void mm_free_pages(MM* mm, void* virt, size_t num_pages);

void mm_free(MM* mm);
void mm_free_region(MM* mm, MemoryRegion* region);

void* find_mmap_region(MM* mm, size_t len); 

#endif
