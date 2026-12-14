#include "multitasking.h"
#include "printf.h"
#include "vm.h"
#include <memory/kmap.h>
#include <memory/layout.h>
#include <memory/paging.h>
#include <types.h>

static uint8_t kmap_bitmap[NUM_SLOTS / 8];

extern PageDirectory* g_kernel_pd;

extern Task* g_current_task;


void* find_slot()
{
	void* slot;

	for(int i = 0; i < NUM_SLOTS; i++)
	{
		if(!((kmap_bitmap[i / 8] >> (i % 8)) & 1))
		{
			slot = (void*) KERNEL_MAP_VADDR + i * PAGE_SIZE;	
			kmap_bitmap[i / 8] |= (1 << (i % 8));
			break;
		}
	}

	return slot;
}

void* kmap(void* page)
{
	char* slot = find_slot();
	map_page_pd_flags(g_kernel_pd, page, slot, PTE_PRESENT | PTE_RW);
	return slot;
}

void kunmap(void* page)
{
	uint32_t slot_idx = (((uint32_t) page) - KERNEL_MAP_VADDR) / PAGE_SIZE;
	kmap_bitmap[slot_idx / 8] &= ~(1 << (slot_idx % 8));

	unmap(g_kernel_pd, page);
}
