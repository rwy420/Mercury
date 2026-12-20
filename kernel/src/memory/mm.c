#include <memory/mm.h>
#include <memory/common.h>
#include <memory/layout.h>
#include <memory/heap.h>
#include <memory/kmap.h>
#include <math.h>

extern PageDirectory* g_kernel_pd;

MM* mm_create(uint32_t flags)
{
	MM* mm = kmalloc(sizeof(MM));
	if(!mm) return 0;
	memset(mm, 0, sizeof(MM)); 

	mm->flags = flags;

	if(flags & MM_KERNEL)
	{
		mm->pd = g_kernel_pd;
	}
	else
	{
		PageDirectory* directory = (PageDirectory*) virtual_to_physical(kmalloc_aligned(PAGE_SIZE, sizeof(PageDirectory)));
		if(!directory) 
		{
			kfree(mm);
			return 0;
		}

		memset(directory, 0, sizeof(PageDirectory));

		directory->entries[0] = g_kernel_pd->entries[0];
		for(int i = PD_INDEX(KERNEL_VADDR); i < 1024; i++)
		{
			directory->entries[i] = g_kernel_pd->entries[i];
		}

		mm->pd = directory;
	}

	return mm;
}

void mm_destory(MM* mm)
{
	kfree_aligned(mm->pd);

	MemoryRegion* region = mm->regions;
	while(region)
	{
		kfree(region);
		region = region->next;
	}

	kfree(mm);
}

void copy_from_mm(MM* target, void* buffer, uint32_t src, size_t size)
{
	size_t offset = 0;

	while(offset < size)
	{
		void* s = (void*) src + offset;

		size_t page_off = ((uint32_t) s) & (PAGE_SIZE - 1);
		size_t chunk = min(PAGE_SIZE - page_off, size - offset);

		uint32_t phys = virtual_to_physical_pd(target->pd, s);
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

		uint32_t phys = virtual_to_physical_pd(target->pd, d);
		void* slot = kmap((void*) phys);

		memcpy((char*) slot + page_off, s + offset, chunk);

		kunmap(slot);
		offset += chunk;
	}
}
