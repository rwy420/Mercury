#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/heap.h>
#include <memory/layout.h>
#include <string.h>
#include <memory/kmap.h>
#include <vesa.h>
#include <vm.h>
#include <errno.h>

extern PML4T 	bootstrap_pml4t;
extern PDPT 	bootstrap_pdpt0;
extern PDT 	bootstrap_pdt0;
extern PT 	bootstrap_pt0;

PML4T* 		g_kernel_pmlt4;

static PDPT 	pmap_pdpt __attribute__((aligned(PAGE_SIZE)));
static PDT 	pmap_pdt0g __attribute__((aligned(PAGE_SIZE)));
static PDT 	pmap_pdt1g __attribute__((aligned(PAGE_SIZE)));

PDPT* p_pmap_pdpt = (PDPT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdpt);
PDT* p_pmap_pdt0g = (PDT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdt0g);
PDT* p_pmap_pdt1g = (PDT*) KVIRT_TO_PHYS((uint64_t) &pmap_pdt0g);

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
	PDPT* pdpt = (PDPT*) (*entry & PADDR_MASK);
	entry = &pdpt->entries[pdpt_idx];
	if(!entry) return 0;
	PDT* pdt = (PDT*) (*entry & PADDR_MASK);
	entry = &pdt->entries[pdt_idx];
	if (!entry) return 0;
	PT* pt = (PT*) (*entry & PADDR_MASK);
	
	return &pt->entries[pt_idx];
}

uint64_t virtual_to_physical(PML4T* pml4t, uint64_t virt)
{
	return *virt_to_pte(pml4t, virt);
}

int map(PML4T* pml4t, uint64_t virt, uint64_t phys, uint32_t flags)
{
	uint16_t pml4t_idx = PML4T_INDEX(virt);
	uint16_t pdpt_idx = PDPT_INDEX(virt);
	uint16_t pdt_idx = PDT_INDEX(virt);
	uint16_t pt_idx = PT_INDEX(virt);

	uint64_t* entry = &pml4t->entries[pml4t_idx];
	if(!entry)
	{
		*entry = (uint64_t) alloc_frame() & PADDR_MASK;
		dbgprintf("Allocated PDPT (0x%x) for 0x%x\n", *entry, virt);
		if(!*entry) return -ENOMEM;
		*entry &= P_PRESENT | P_RW;
	}
	PDPT* pdpt = (PDPT*) (*entry & PADDR_MASK);

	entry = &pdpt->entries[pdpt_idx];
	if(!entry)
	{
		*entry = (uint64_t) alloc_frame() & PADDR_MASK;
		dbgprintf("Allocated PDT (0x%x) for 0x%x\n", *entry, virt);
		if(!entry) return -ENOMEM;
		*entry &= P_PRESENT | P_RW;
	}
	PDT* pdt = (PDT*) (*entry & PADDR_MASK);
	
	entry = &pdt->entries[pdt_idx];
	if(!entry)
	{
		*entry = (uint64_t) alloc_frame() & PADDR_MASK;
		dbgprintf("Allocated PT (0x%x) for 0x%x\n", *entry, virt);
		if(!entry) return -ENOMEM;
		*entry &= P_PRESENT | P_RW;
	}
	PT* pt = (PT*) (*entry & PADDR_MASK);

	entry = &pt->entries[pt_idx];

	*entry = virt & PADDR_MASK;
	*entry &= flags;

	return 0;
}

int unmap(PML4T* pml4t, uint64_t virt)
{

}

int map_area(PML4T* pml4t, uint64_t virt, uint64_t phys, uint32_t flags, size_t num_pages)
{
	for(uint64_t offset = 0; offset < num_pages * PAGE_SIZE; offset += PAGE_SIZE)
		map(pml4t, virt + offset, phys + offset, flags);


	return 0;
}

int unmap_area(PML4T* pml4t, uint64_t virt, size_t num_pages)
{

}

PML4T* paging_init()
{
	// Hardcoded physmap of the first two GB
	for(int i = 0; i < 512; i++)
		pmap_pdt0g.entries[i] = (i * 0x200000) | P_PRESENT | P_RW | P_HUGE_PAGE;

	for(int i = 0; i < 512; i++)
		pmap_pdt1g.entries[i] = (0x40000000 + i * 0x200000) | P_PRESENT | P_RW | P_HUGE_PAGE;

	p_pmap_pdpt->entries[PDPT_INDEX(PHYS_BASE)] = ((uint64_t) p_pmap_pdt0g) | P_PRESENT | P_RW;
	p_pmap_pdpt->entries[PDPT_INDEX(PHYS_BASE + 0x40000000)] = ((uint64_t) p_pmap_pdt1g) | P_PRESENT | P_RW;

	bootstrap_pml4t.entries[PML4T_INDEX(PHYS_BASE)] = ((uint64_t) p_pmap_pdpt) | P_PRESENT | P_RW;
	//bootstrap_pml4t.entries[0] = 0;

	return g_kernel_pmlt4;
}
