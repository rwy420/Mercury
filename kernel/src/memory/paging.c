#include "math.h"
#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/heap.h>
#include <memory/layout.h>
#include <memory/common.h>
#include <memory/kmap.h>
#include <vesa.h>
#include <vm.h>

static PageTable zero_table			__attribute__((aligned(PAGE_SIZE)));
static PageTable kernel_tables[256]	__attribute__((aligned(PAGE_SIZE)));
static PageDirectory kernel_pd		__attribute__((aligned(PAGE_SIZE)));
static PageDirectory* current_pd	= 0;

PageDirectory* g_kernel_pd			= 0;

void set_pd(PageDirectory* pd)
{
	current_pd = pd;
	__asm__ volatile("movl %%EAX, %%CR3" : : "a" (current_pd));
}

PageDirectory* create_kernel_pd()
{
    PageDirectory* directory = (PageDirectory*) virtual_to_physical(kmalloc_aligned(PAGE_SIZE, sizeof(PageDirectory)));
	if(!directory) return 0;
	memset(directory, 0, sizeof(PageDirectory));

	//TODO: start i at 3GB and fix sections where this would cause problems.
	directory->entries[0] = g_kernel_pd->entries[0];
	for(int i = PD_INDEX(KERNEL_VADDR); i < 1024; i++)
	{
		directory->entries[i] = g_kernel_pd->entries[i];
	}

	return directory;
}

uint32_t virtual_to_physical(void* v_address)
{
	return virtual_to_physical_pd(current_pd, v_address);
}

uint32_t virtual_to_physical_pd(PageDirectory* pd, void* v_address)
{
    uint32_t virt = (uint32_t) v_address;

    uint32_t pd_index = virt >> 22;
    uint32_t pt_index = (virt >> 12) & 0x3FF;
    uint32_t page_offset = virt & 0xFFF;

    uint32_t pd_entry = pd->entries[pd_index];
    uint32_t* page_table = (uint32_t*)(pd_entry & ~0xFFF);
    uint32_t pt_entry = page_table[pt_index];

    uint32_t phys_frame = pt_entry & ~0xFFF;
    return phys_frame + page_offset;
}

void flush_tlb_entry(uint32_t v_address)
{
	asm volatile("invlpg (%0)" : : "r" (v_address) : "memory");
}

void map_page_pd(PageDirectory* pd, void* phys_addr, void* virt_addr)
{
	map_page_pd_flags(pd, phys_addr, virt_addr, PDE_PRESENT | PDE_RW | PDE_USER);
}

void map_page_pd_flags(PageDirectory* pd, void* p_address, void* v_address, int flags)
{
    uint32_t paddr = (uint32_t)p_address;
    uint32_t vaddr = (uint32_t)v_address;

    uint32_t pd_index = PD_INDEX(vaddr);
    uint32_t pt_index = PT_INDEX(vaddr);

    // Allocate pt if necessary
    if (!(pd->entries[pd_index] & PDE_PRESENT))
	{
		PageTable* pt = (PageTable*) kmalloc_aligned(4096, 4096);
        memset(pt, 0, sizeof(PageTable));
        pd->entries[pd_index] = virtual_to_physical(pt) | flags;
    }
		
	PageTable* pt = (PageTable*) PAGE_PHYS_ADDRESS(&pd->entries[pd_index]);
    pt->entries[pt_index] = paddr | flags;
}

void map_page(void* p_address, void* v_address)
{
	map_page_pd(current_pd, p_address, v_address);
}

void unmap(PageDirectory* pd, void* v_address)
{
	uint32_t vaddr = (uint32_t) v_address;

	uint32_t pd_index = PD_INDEX(vaddr);
	uint32_t pt_index = PT_INDEX(vaddr);

	if(!(pd->entries[pd_index] & PDE_PRESENT))
	{
		dbgprintf("UNMAP ON NON-PRESENT PT <0x%x>\n", vaddr);
		return;
	}

	PageTable* pt = (PageTable*) PAGE_PHYS_ADDRESS(&pd->entries[pd_index]);
	
	if(!pt)
	{
		dbgprintf("UNMAP ON UNMAPPED PAGE <0x%x>", vaddr);
		return;
	}

	flush_tlb_entry(vaddr);
	pt->entries[pt_index] &= ~PTE_PRESENT;
}

void map_area(PageDirectory* pd, void* p_address, void* v_address, size_t num_pages, int flags)
{
	if(!flags) flags = PTE_PRESENT | PTE_RW;

	for(int i = 0; i < num_pages; i++)
	{
		void* p_page = (void*) p_address + i * PAGE_SIZE;
		void* v_page = (void*) v_address + i * PAGE_SIZE;
		map_page_pd_flags(pd, p_page, v_page, flags);
	}
}

void unmap_area(PageDirectory* pd, void* v_address, size_t num_pages)
{
	for(int i = 0; i < num_pages; i++)
	{
		void* v_page = (void*) v_address + i * PAGE_SIZE;
		unmap(pd, v_page);
	}
}

void* alloc_page(PageDirectory* pd, int flags)
{
	void* result = alloc_frame();
	if(!result) return 0;

	if(!flags) flags = PTE_PRESENT | PTE_RW;

	map_page_pd_flags(pd, result, result, flags);

	return result;
}

void free_page(PageDirectory* pd, void* page)
{
	free_frame(page);
	unmap(pd, page);
}

void* alloc_pages(PageDirectory* pd, size_t num, int flags)
{
	void* result = alloc_frames(num);

	if(!result) return 0;

	if(!flags) flags = PTE_PRESENT | PTE_RW;

	for(int i = 0; i < num; i++)
	{
		void* frame = (void*) result + i * FRAME_SIZE;
		map_page_pd_flags(pd, frame, frame, flags);
	}

	return result;
}

void free_pages(PageDirectory* pd, void* pages, size_t num)
{
	free_frames(pages, num);

	for(int i = 0; i < num; i++)
	{
		void* frame = (void*) pages + i * FRAME_SIZE;
		unmap(pd, frame);
	}
}

void paging_init()
{
	g_kernel_pd = &kernel_pd;

	for(uint32_t i = 0; i < 256; i++) kernel_pd.entries[768 + i] = ((uint32_t) &kernel_tables[i]) | PDE_PRESENT | PDE_RW;

	map_area(&kernel_pd, 0x0, (void*) KERNEL_VADDR, DIRECT_MAP_SIZE / PAGE_SIZE, 0);

	for(uint32_t i = 0x0, frame = 0x0, virt = 0; i < 1024; i++, frame += PAGE_SIZE, virt += PAGE_SIZE)
	{
		uint32_t page = 0;
		page |= PTE_PRESENT;
		page |= PTE_RW;
		SET_FRAME(&page, frame);

		zero_table.entries[PT_INDEX(virt)] = page;
	}

	uint32_t* entry = &kernel_pd.entries[PD_INDEX(0)];
	*entry |= PDE_PRESENT;
	*entry |= PDE_RW;
	SET_FRAME(entry, (uint32_t) &zero_table);

	set_pd(&kernel_pd);
	__asm__ volatile("movl %CR0, %EAX; orl $0x80000011, %EAX; movl %EAX, %CR0; addl $0xC0000000, %ESP");
}

void copy_from_pd(PageDirectory* target, void* buffer, uint32_t src, size_t size)
{
	size_t offset = 0;

	while(offset < size)
	{
		void* s = (void*) src + offset;

		size_t page_off = ((uint32_t) s) & (PAGE_SIZE - 1);
		size_t chunk = min(PAGE_SIZE - page_off, size - offset);

		uint32_t phys = virtual_to_physical_pd(target, s);
		void* slot = kmap((void*) phys);

		memcpy(buffer + offset, (char*) slot + page_off, chunk);

		kunmap(slot);
		offset += chunk;
	}
}

void copy_to_pd(PageDirectory* target, void* src, void* dest, size_t size)
{
	size_t offset = 0;
	const char* s = (const char*) src;

	while(offset < size)
	{
		char* d = (char*) dest + offset;

		size_t page_off = ((uint32_t) d) & (PAGE_SIZE - 1);
		size_t chunk = min(PAGE_SIZE - page_off, size - offset);

		uint32_t phys = virtual_to_physical_pd(target, d);
		void* slot = kmap((void*) phys);

		memcpy((char*) slot + page_off, s + offset, chunk);

		kunmap(slot);
		offset += chunk;
	}
}
