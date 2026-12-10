#include <vm.h>
#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/heap.h>
#include <memory/layout.h>
#include <memory/common.h>
#include <vesa.h>

extern void v_kernel_start();
static PageTable kernel_tables[256] __attribute__((aligned(0x1000)));

PageDirectory* g_current_pd = 0;
PageDirectory* g_kernel_pd = 0;

void set_pd(PageDirectory* pd)
{
	g_current_pd = pd;
	__asm__ __volatile__("movl %%EAX, %%CR3" : : "a" (g_current_pd));
}

PageDirectory* get_pd()
{
	return g_current_pd;
}

PageDirectory* create_kernel_pd()
{
    PageDirectory* directory = (PageDirectory*) virtual_to_physical(kmalloc_aligned(4096, 4096));
	if(!directory) return 0;

	for(int i = 0; i < 1024; i++)
	{
		directory->entries[i] = g_kernel_pd->entries[i];
	}

	return directory;
}

uint32_t virtual_to_physical(void* v_address) {
    uint32_t virt = (uint32_t) v_address;

    uint32_t pd_index = virt >> 22;
    uint32_t pt_index = (virt >> 12) & 0x3FF;
    uint32_t page_offset = virt & 0xFFF;

    uint32_t pd_entry = g_current_pd->entries[pd_index];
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
    if (!(pd->entries[pd_index] & PDE_PRESENT)) {
        PageTable* pt = (PageTable*) kmalloc_aligned(4096, 4096);
        memset(pt, 0, sizeof(PageTable));
        pd->entries[pd_index] = virtual_to_physical(pt) | flags;
    }

    PageTable* pt = (PageTable*) PAGE_PHYS_ADDRESS(&pd->entries[pd_index]);
    pt->entries[pt_index] = paddr | flags;

    flush_tlb_entry(vaddr);
}

void map_page(void* p_address, void* v_address)
{
	map_page_pd(g_current_pd, p_address, v_address);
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
    PageDirectory* directory = (PageDirectory*) 0x90000;  //kmalloc_aligned(4096, 4096 * 3); //malloc(4096 * 3);

	memset(directory, 0, sizeof(PageDirectory));
	//for(uint32_t i = 0; i < 1024; i++) directory->entries[i] = 0x02;

	g_kernel_pd = directory;

	PageTable* table = (PageTable*) 0x93000; //kmalloc_aligned(4096, 4096); //malloc(4096);
	PageTable* table_3g = (PageTable*) 0x94000; //kmalloc_aligned(4096, 4096); //malloc(4096);

	memset(table, 0x0, sizeof(PageTable));
	memset(table_3g, 0x0, sizeof(PageTable));

	for(uint32_t i = 0; i < 256; i++) directory->entries[768 + i] = ((uint32_t) &kernel_tables[i]) | PDE_PRESENT | PDE_RW;

	for(uint32_t i = 0, frame = 0, virt = 0; i < 1024; i++, frame += PAGE_SIZE, virt += PAGE_SIZE)
	{
		uint32_t page = 0;
		page |= PTE_PRESENT;
		page |= PTE_RW;
		SET_FRAME(&page, frame);

		table_3g->entries[PT_INDEX(virt)] = page;
	}

	for(uint32_t i = 0x0, frame = 0x0, virt = KERNEL_VADDR; i < 1024; i++, frame += PAGE_SIZE, virt += PAGE_SIZE)
	{
		uint32_t page = 0;
		page |= PTE_PRESENT;
		page |= PTE_RW;
		SET_FRAME(&page, frame);

		table->entries[PT_INDEX(virt)] = page;
	}

	uint32_t* entry = &directory->entries[PD_INDEX(KERNEL_VADDR)];
	*entry |= PDE_PRESENT;
	*entry |= PDE_RW;
	SET_FRAME(entry, (uint32_t) table);

	uint32_t* entry2 = &directory->entries[PD_INDEX(0x00000000)];
	*entry2 |= PDE_PRESENT;
	*entry2 |= PDE_RW;
	SET_FRAME(entry2, (uint32_t) table_3g);

	set_pd(directory);
	__asm__ __volatile__ ("movl %CR0, %EAX; orl $0x80000011, %EAX; movl %EAX, %CR0; add $0xC0000000, %ESP");
}
