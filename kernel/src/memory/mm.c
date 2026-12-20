#include <memory/mm.h>
#include <memory/common.h>
#include <memory/layout.h>
#include <memory/heap.h>

#include <vm.h>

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
