#include "memory/paging.h"
#include <memory/mm.h>
#include <string.h>
#include <memory/layout.h>
#include <memory/heap.h>
#include <memory/kmap.h>
#include <memory/frames.h>
#include <math.h>
#include <vm.h>

extern PML4T* g_kernel_pmlt4;

MM* mm_create(uint32_t flags)
{
	MM* mm = kmalloc(sizeof(MM));
	if(!mm) return 0;
	memset(mm, 0, sizeof(MM)); 

	mm->flags = flags;

	if(flags & MM_KERNEL)
	{
		mm->pml4t = g_kernel_pmlt4;
	}
	else
	{
		//PageDirectory* directory = (PageDirectory*) virtual_to_physical(kmalloc_aligned(PAGE_SIZE, sizeof(PageDirectory)));
		PML4T* pml4t = alloc_frame();
		if(!pml4t) 
		{
			kfree(mm);
			return 0;
		}

		memset((void*) PHYS_TO_VIRT((uint64_t) pml4t), 0, sizeof(PML4T));

		//directory->entries[0] = g_kernel_pd->entries[0];
		for(int i = 256; i < 512; i++)
		{
			pml4t->entries[i] = g_kernel_pmlt4->entries[i];
		}

		mm->pml4t = pml4t;
	}

	return mm;
}

void mm_destroy(MM* mm)
{
	mm_free(mm);

	if(!(mm->flags & MM_KERNEL)) free_frame(mm->pml4t);

	kfree(mm);
}

static MemoryRegion* mm_create_region(MM* mm, void* start, size_t size, uint32_t flags)
{
	MemoryRegion* region = kmalloc(sizeof(MemoryRegion));
	if(!region) return 0;

	region->start = start;
	region->size = size;
	region->flags = flags;
	region->next = 0;
		
	if(mm->regions)
	{
		MemoryRegion* current = mm->regions;
		while(current->next) current = current->next;

		current->next = region;
	}
	else
	{
		mm->regions = region;
	}

	return region;
}

static void mm_remove_region_at(MM* mm, void* virt)
{
	dbgprintf("<Unhandled> MM: Remove region at 0x%x\n", (uint32_t) virt);
}

void* mm_alloc_page(MM* mm, void* virt, int page_flags)
{
	void* frame = alloc_frame();
	if(!frame) return 0;

	map(mm->pml4t, (uint64_t) frame, (uint64_t) virt, page_flags);
	mm_create_region(mm, virt, PAGE_SIZE, REGION_ALLOCATED_PPAGE);

	return frame;
}

void* mm_alloc_pages(MM* mm, void* virt, size_t num_pages, int page_flags)
{
	void* frames = alloc_frames(num_pages);
	if(!frames) return 0;

	map_area(mm->pml4t, (uint64_t) frames, (uint64_t) virt, page_flags, num_pages);
	mm_create_region(mm, virt, num_pages * PAGE_SIZE, REGION_ALLOCATED_PPAGE);

	return frames;
}

void mm_free_page(MM* mm, void* virt)
{
	void* phys = (void*) virtual_to_physical(mm->pml4t, (uint64_t) virt);
	free_frame(phys);

	unmap(mm->pml4t, (uint64_t) virt);
	mm_remove_region_at(mm, virt);
}

void mm_free_pages(MM* mm, void* virt, size_t num_pages)
{
	void* phys = (void*) virtual_to_physical(mm->pml4t, (uint64_t) virt);
	free_frames(phys, num_pages);

	unmap_area(mm->pml4t, (uint64_t) virt, num_pages);
	mm_remove_region_at(mm, virt);
}

// This function is "destructive" and the MM is not meant to be used after mm_free since it's not cleaing up the list
// At least we don't get memory leaks (I hope)
void mm_free(MM* mm)
{
	MemoryRegion* current = mm->regions;

	while(current)
	{
		mm_free_region(mm, current);
		
		current = current->next;
	}
}

void mm_free_region(MM* mm, MemoryRegion* region)
{
	MemoryRegion* current = mm->regions;

	while(current)
	{
		if(current == region)
		{
			if(region->flags & REGION_ALLOCATED_PPAGE)
			{
				uint64_t phys = virtual_to_physical(mm->pml4t, (uint64_t) region->start);
				size_t num_pages = region->size / PAGE_SIZE;
				free_frames((void*) phys, num_pages);
				break;
			}

			dbgprintf("MM: Freeing region with flags %u is not handled!\n", region->flags);
		}

		current = current->next;
	}
}

void copy_from_mm(MM* target, void* buffer, uint32_t src, size_t size)
{
	size_t offset = 0;

	while(offset < size)
	{
		void* s = (void*) src + offset;

		size_t page_off = ((uint32_t) s) & (PAGE_SIZE - 1);
		size_t chunk = min(PAGE_SIZE - page_off, size - offset);

		uint64_t phys = virtual_to_physical(target->pml4t, (uint64_t) s);
		void* slot = kmap((void*) phys);

		memcpy(buffer + offset, (char*) slot + page_off, chunk);

		kunmap(slot);
		offset += chunk;
	}
}

void copy_to_mm(MM* target, void* src, void* dest, size_t size)
{
	size_t offset = 0;
	const char* s = (const char*) src;

	while(offset < size)
	{
		char* d = (char*) dest + offset;

		size_t page_off = ((uint32_t) d) & (PAGE_SIZE - 1);
		size_t chunk = min(PAGE_SIZE - page_off, size - offset);

		uint64_t phys = virtual_to_physical(target->pml4t, (uint64_t) d);
		void* slot = kmap((void*) phys);

		memcpy((char*) slot + page_off, s + offset, chunk);

		kunmap(slot);
		offset += chunk;
	}
}
