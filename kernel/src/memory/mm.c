#include <memory/mm.h>
#include <memory/paging.h>
#include <string.h>
#include <memory/layout.h>
#include <memory/heap.h>
#include <memory/frames.h>
#include <vm.h>

extern PML4T* g_kernel_pml4t;

MM* mm_create(uint32_t flags)
{
	MM* mm = kmalloc(sizeof(MM));
	if(!mm) return 0;
	memset(mm, 0, sizeof(MM)); 

	mm->flags = flags;
	mm->mmap_cursor = USER_MMAP_BASE;
	mm->refcount = 1;
	
	if(flags & MM_KERNEL)
	{
		mm->pml4t = g_kernel_pml4t;
	}
	else
	{
		PML4T* pml4t = (PML4T*) PHYS_TO_VIRT(alloc_frame());
		if(!pml4t) 
		{
			kfree(mm);
			return 0;
		}

		memset(pml4t, 0, sizeof(PML4T));

		for(int i = 256; i < 512; i++)
		{
			pml4t->entries[i] = g_kernel_pml4t->entries[i];
		}

		mm->pml4t = pml4t;
	}

	return mm;
}

void mm_destroy(MM* mm)
{
	mm->refcount--;
	if(mm->refcount) return;

	mm_free(mm);

	if(!(mm->flags & MM_KERNEL)) free_frame(mm->pml4t); //TODO this isn't enough; need to free all the PDPTs, PDTs and PTs that were allocated as well

	kfree(mm);
}

static int region_free(MM* mm, void* virt)
{
	uint64_t addr = (uint64_t) virt;

	MemoryRegion* current = mm->regions;
	while(current)
	{
		uint64_t start = (uint64_t) current->start;
		uint64_t end = start + current->size;

		if(addr > start && addr < end) return 0;

		current = current->next;
	}

	return 1;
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

void* mm_alloc_page(MM* mm, void* virt, uint32_t page_flags, uint32_t region_flags)
{
	void* frame = alloc_frame();
	if(!frame) return 0;
	
	region_flags |= (virt) ? REGION_ALLOCATED_VPAGE : REGION_ALLOCATED_PPAGE;

	if(virt) map(mm->pml4t, (uint64_t) frame, (uint64_t) virt, page_flags);
	mm_create_region(mm, (virt) ? virt : frame, PAGE_SIZE, region_flags);

	return frame;
}

void* mm_alloc_pages(MM* mm, void* virt, size_t num_pages, uint32_t page_flags, uint32_t region_flags)
{
	void* frames = alloc_frames(num_pages);
	if(!frames) return 0;

	region_flags |= (virt) ? REGION_ALLOCATED_VPAGE : REGION_ALLOCATED_PPAGE;

	if(virt) map_area(mm->pml4t, (uint64_t) frames, (uint64_t) virt, page_flags, num_pages);
	mm_create_region(mm, (virt) ? virt : frames, num_pages * PAGE_SIZE, region_flags);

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
	if(region->flags & REGION_ALLOCATED_VPAGE)
	{
		uint64_t phys = virtual_to_physical(mm->pml4t, (uint64_t) region->start);
		size_t num_pages = region->size / PAGE_SIZE;
		free_frames((void*) phys, num_pages);
		return;		
	}
	else if(region->flags & REGION_ALLOCATED_PPAGE)
	{
		free_frames(region->start, region->size / FRAME_SIZE);
		return;
	}

	dbgprintf("MM: Freeing region with flags %u is not handled!\n", region->flags);
}

//TODO handle free'ing and watch out for overlapping
void* find_mmap_region(MM* mm, size_t len)
{
	void* result;
	result = (void*) mm->mmap_cursor;
	mm->mmap_cursor += len;

	return result;
}
