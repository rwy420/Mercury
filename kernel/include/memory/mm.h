#ifndef __MERCURY__MEMORY__MM_H
#define __MERCURY__MEMORY__MM_H

#include <memory/paging.h>

typedef enum
{
	MM_KERNEL = 0x01
} MM_FLAGS;

typedef enum
{
	REGION_ALLOCATED_PPAGE 	= 0x01, // Phys page
	REGION_MAPPING 		= 0x02,
	REGION_KERNEL 		= 0x04,
	REGION_COW 		= 0x08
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
	PageDirectory* pd;
	MemoryRegion* regions;
	uint32_t flags;
} MM;

MM* mm_create(uint32_t flags);
void mm_destroy(MM* mm);

void* mm_alloc_page(MM* mm, void* virt, int page_flags);
void* mm_alloc_pages(MM* mm, void* virt, size_t num_pages, int page_flags);

void mm_free_page(MM* mm, void* virt);
void mm_free_pages(MM* mm, void* virt, size_t num_pages);

void mm_free(MM* mm);
void mm_free_region(MM* mm, MemoryRegion* region);

void copy_from_mm(MM* target, void* buffer, uint32_t src, size_t size);
void copy_to_mm(MM* target, void* src, void* dest, size_t size);

#endif
