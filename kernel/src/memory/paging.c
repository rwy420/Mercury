#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/heap.h>
#include <memory/layout.h>
#include <string.h>
#include <vesa.h>
#include <vm.h>

extern PML4T 	bootstrap_pml4t;
extern PDPT 	bootstrap_pdpt0;
extern PDT 	bootstrap_pdt0;
extern PT 	bootstrap_pt0;

PML4T* 		g_kernel_pml4t;

static PDPT 	pmap_pdpt __attribute__((aligned(PAGE_SIZE)));
static PDT 	pmap_pdt0g __attribute__((aligned(PAGE_SIZE)));
static PDT 	pmap_pdt1g __attribute__((aligned(PAGE_SIZE)));
static PDT 	pmap_pdt4g __attribute__((aligned(PAGE_SIZE)));

PDPT* p_pmap_pdpt = (PDPT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdpt);
PDT* p_pmap_pdt0g = (PDT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdt0g);
PDT* p_pmap_pdt1g = (PDT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdt1g);
PDT* p_pmap_pdt4g = (PDT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdt4g);

static void flush_tlb_entry(uint64_t virt)
{
	asm volatile("invlpg (%0)" : : "r" (virt) : "memory");
}

static uint64_t* virt_to_pte(PML4T* pml4t, uint64_t virt)
{
	uint16_t pml4t_idx = PML4T_INDEX(virt);
	uint16_t pdpt_idx = PDPT_INDEX(virt);
	uint16_t pdt_idx = PDT_INDEX(virt);
	uint16_t pt_idx = PT_INDEX(virt);

	uint64_t* entry = &pml4t->entries[pml4t_idx];
	if(!entry) return 0;	
	PDPT* pdpt = (PDPT*) PHYS_TO_VIRT((*entry & PADDR_MASK));
	entry = &pdpt->entries[pdpt_idx];
	if(!entry) return 0;
	PDT* pdt = (PDT*) PHYS_TO_VIRT((*entry & PADDR_MASK));
	entry = &pdt->entries[pdt_idx];
	if (!entry) return 0;
	PT* pt = (PT*) PHYS_TO_VIRT((*entry & PADDR_MASK));
	entry = &pt->entries[pt_idx];

	return entry;
}

static uint64_t* next_table(uint64_t* table, int idx)
{
	if(!(table[idx] & P_PRESENT))
	{
		uint64_t frame = (uint64_t) alloc_frame();
		if(!frame) return 0;
		memset((void*) PHYS_TO_VIRT(frame), 0, PAGE_SIZE);

		table[idx] = (frame & PADDR_MASK) | P_PRESENT | P_RW | P_USER;
	}

	return (uint64_t*) ((uint64_t) table[idx] & PADDR_MASK);
}

uint64_t virtual_to_physical(PML4T* pml4t, uint64_t virt)
{
	uint64_t* pte = virt_to_pte(pml4t, virt);
	if(!pte) return 0;

	return (*pte & PADDR_MASK) + virt % PAGE_SIZE;
}

int map(PML4T* pml4t, uint64_t phys, uint64_t virt, uint32_t flags)
{
	uint16_t pml4t_idx = PML4T_INDEX(virt);
	uint16_t pdpt_idx = PDPT_INDEX(virt);
	uint16_t pdt_idx = PDT_INDEX(virt);
	uint16_t pt_index = PT_INDEX(virt);

	uint64_t* pdpt = next_table((uint64_t*) pml4t, pml4t_idx);
	uint64_t* pdt = next_table((uint64_t*) PHYS_TO_VIRT((uint64_t) pdpt), pdpt_idx);
	uint64_t* pt = next_table((uint64_t*) PHYS_TO_VIRT((uint64_t) pdt), pdt_idx);
	uint64_t* page = &((uint64_t*) PHYS_TO_VIRT((uint64_t) pt))[pt_index];

	*page = (phys & PADDR_MASK) | flags;
	return 0;
}


int unmap(PML4T* pml4t, uint64_t virt)
{
}

int map_area(PML4T* pml4t, uint64_t phys, uint64_t virt, uint32_t flags, size_t num_pages)
{
	for(uint64_t offset = 0; offset < num_pages * PAGE_SIZE; offset += PAGE_SIZE)
		map(pml4t, phys + offset, virt + offset, flags);


	return 0;
}

int unmap_area(PML4T* pml4t, uint64_t virt, size_t num_pages)
{

}

int page_set_flags(PML4T* pml4t, uint64_t virt, uint32_t flags)
{
	uint64_t* pte = virt_to_pte(pml4t, virt);
	if(!pte) return 0;

	*pte = (*pte & PADDR_MASK) | flags;
	return 0;
}

PML4T* paging_init()
{
	g_kernel_pml4t = (PML4T*) PHYS_TO_VIRT((uint64_t) &bootstrap_pml4t);

	// Hardcoded physmap of the first two GB
	for(int i = 0; i < 512; i++)
		pmap_pdt0g.entries[i] = (i * 0x200000) | P_PRESENT | P_RW | P_HUGE_PAGE;

	for(int i = 0; i < 512; i++)
		pmap_pdt1g.entries[i] = (0x40000000 + i * 0x200000) | P_PRESENT | P_RW | P_HUGE_PAGE;

	for(int i = 0; i < 512; i++)
		pmap_pdt4g.entries[i] = (0xC0000000 + i * 0x200000) | P_PRESENT | P_RW | P_HUGE_PAGE;

	p_pmap_pdpt->entries[PDPT_INDEX(PHYS_BASE)] = ((uint64_t) p_pmap_pdt0g) | P_PRESENT | P_RW;
	p_pmap_pdpt->entries[PDPT_INDEX(PHYS_BASE + 0x40000000)] = ((uint64_t) p_pmap_pdt1g) | P_PRESENT | P_RW;
	p_pmap_pdpt->entries[PDPT_INDEX(PHYS_BASE + 0xC0000000)] = ((uint64_t) p_pmap_pdt4g) | P_PRESENT | P_RW;



	bootstrap_pml4t.entries[PML4T_INDEX(PHYS_BASE)] = ((uint64_t) p_pmap_pdpt) | P_PRESENT | P_RW;
//	bootstrap_pml4t.entries[0] = 0;

	return g_kernel_pml4t;
}
