#ifndef __MERCURY__MEMORY__PAGING_H
#define __MERCURY__MEMORY__PAGING_H

#include <types.h>
#include <hardware/interrupts.h>

#define PAGES_PER_TABLE 1024
#define TABLES_PER_DIRECTORY 1024
#define PAGE_SIZE 4096

#define SET_FRAME(entry, addr) (*(entry) = (*(entry) & 0xFFF) | ((addr) & 0xFFFFF000))
#define EXTRACT_FRAME(val) ((val) & 0xFFFFF000)
#define PAGE_PHYS_ADDRESS(entry_ptr) ((*(entry_ptr)) & 0xFFFFF000)

#define PD_INDEX(addr) (((addr) >> 22) & 0x3FF)
#define PT_INDEX(addr) (((addr) >> 12) & 0x3FF)

typedef enum
{
	PTE_PRESENT = 0x01,
	PTE_RW = 0x02,
	PTE_USER = 0x04,
	PTE_WRITE_THROUGH = 0x08,
	PTE_CACHE_DISABLE = 0x10,
	PTE_ACCESSED = 0x20,
	PTE_DIRTY = 0x40,
	PTE_PAT = 0x80,
	PTE_GLOBAL = 0x100,
	PTE_FRAME = 0xFFFFF000
} PAGE_TABLE_FLAGS;

typedef enum
{
	PDE_PRESENT = 0x01,
	PDE_RW = 0x02,
	PDE_USER = 0x04,
	PDE_WRITE_THROUGH = 0x08,
	PDE_CACHE_DISABLE = 0x10,
	PDE_ACCESSED = 0x20,
	PDE_DIRTY = 0x40,
	PDE_PAGE_SIZE = 0x80,
	PDE_GLOBAL = 0x100,
	PDE_PAT = 0x2000,
	PDE_FRAME = 0xFFFFF000
} PAGE_DIRECTORY_FLAGS;

typedef struct
{
	uint32_t entries[PAGES_PER_TABLE];
} PageTable;

typedef struct
{
	uint32_t entries[TABLES_PER_DIRECTORY];
} PageDirectory;

uint32_t virtual_to_physical(void* v_address);
uint32_t virtual_to_physical_pd(PageDirectory* pd, void* v_address);


void set_pd(PageDirectory* pd);
PageDirectory* create_kernel_pd();
void flush_tlb_entry(uint32_t v_address);
void map_page_pd(PageDirectory* pd, void* p_address, void* v_address);
void map_page(void* p_address, void* v_address);
void map_page_pd_flags(PageDirectory* pd, void* p_address, void* v_address, int flags);
void unmap(PageDirectory* pd, void* v_address);

void map_area(PageDirectory* pd, void* p_address, void* v_address, size_t num_pages, int flags);
void unmap_area(PageDirectory* pd, void* v_address, size_t num_pages);

void* alloc_page(PageDirectory* pd, int flags);
void free_page(PageDirectory* pd, void* page);
void* alloc_pages(PageDirectory* pd, size_t num, int flags);
void free_pages(PageDirectory* pd, void* pages, size_t num);

void paging_init();

void copy_from_pd(PageDirectory* target, void* buffer, uint32_t src, size_t size);
void copy_to_pd(PageDirectory* target, void* src, void* dest, size_t size);

#endif 
