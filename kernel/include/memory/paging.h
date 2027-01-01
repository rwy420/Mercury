#ifndef __MERCURY__MEMORY__PAGING_H
#define __MERCURY__MEMORY__PAGING_H

#include <types.h>
#include <hardware/interrupts.h>
#include <memory/layout.h>

#define PADDR_MASK 0xFFFFFFFFFF000ULL 
#define PSTRUCT_NENTRIES 512
#define PAGE_SIZE 4096

#define PHYS_TO_VIRT(addr) 	(addr + PHYS_BASE)	
#define VIRT_TO_PHYS(addr) 	(addr - PHYS_BASE)	

#define PML4T_INDEX(addr) 	(((addr) >> 39) & 0x1FF)
#define PDPT_INDEX(addr) 	(((addr) >> 30) & 0x1FF)
#define PDT_INDEX(addr) 	(((addr) >> 21) & 0x1FF)
#define PT_INDEX(addr) 		(((addr) >> 12) & 0x1FF)

#define MAP_FAILED ((void*) -1);

typedef enum
{
	P_PRESENT 	= 0x01,
	P_RW 		= 0x02,
	P_USER 		= 0x04,
	P_WRITE_THROUGH = 0x08,
	P_DISABLE_CACHE = 0x10,
	P_ACCESSED 	= 0x20,
	P_DIRTY 	= 0x40,
	P_HUGE_PAGE 	= 0x80,
	P_GLOBAL 	= 0x100,
	P_NO_EXEC 	= 0x8000000000000000
} PFLAGS;

typedef struct
{
	uint64_t entries[PSTRUCT_NENTRIES];
} PML4T;

typedef struct
{
	uint64_t entries[PSTRUCT_NENTRIES];
} PDPT;

typedef struct
{
	uint64_t entries[PSTRUCT_NENTRIES];
} PDT;

typedef struct
{
	uint64_t entries[PSTRUCT_NENTRIES];
} PT;

uint64_t virtual_to_physical(PML4T* pml4t, uint64_t virt);

int map(PML4T* pml4t, uint64_t phys, uint64_t virt, uint32_t flags);
int unmap(PML4T* pml4t, uint64_t virt);
int map_area(PML4T* pml4t, uint64_t phys, uint64_t virt, uint32_t flags, size_t num_pages);
int unmap_area(PML4T* pml4t, uint64_t virt, size_t num_pages);
int page_set_flags(PML4T* pml4t, uint64_t virt, uint32_t flags);

PML4T* paging_init();

#endif 
