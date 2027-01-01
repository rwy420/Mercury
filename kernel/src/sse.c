#include <sse.h>
#include <string.h>
#include <memory/paging.h>
#include <memory/frames.h>
#include <irqlock.h>

static FPUStatePage* state_page_head;

void* alloc_fpu_state()
{
	uint32_t lock = irq_lock();
	void* result;

	if(!state_page_head)
	{
		state_page_head = (FPUStatePage*) PHYS_TO_VIRT((uint64_t) alloc_frame());
		if(!state_page_head)
		{
			irq_unlock(lock);
			return 0;
		}

		state_page_head->used = 1;
	}

	FPUStatePage* current = state_page_head, *prev = 0;
	while(current)
	{
		if(current->used != 0xFF)
		{
			for(int i = 1; i < 8; i++)
			{
				if(current->used & (1 << i)) continue;

				current->used |= 1 << i;
				result = ((uint8_t*) current) + i * 512;
				goto prep;
			}
		}

		prev = current;
		current = current->next;
	}

	FPUStatePage* new = (FPUStatePage*) PHYS_TO_VIRT((uint64_t) alloc_frame());
	if(!new)
	{
		irq_unlock(lock);
		return 0;
	}

	new->used = 0x2;
	prev->next = new;
	result = ((uint8_t*) new) + 512;

prep:
	memset(result, 0, 512);
	*((uint16_t*) result) = 0x037F; // FCW
	*((uint32_t*) ((char*) result + 0x18)) = 0x1F80; // MXCSR

	irq_unlock(lock);
	return result;
}

void free_fpu_state(void* state)
{
	uint32_t lock = irq_lock();
	FPUStatePage* page = (FPUStatePage*) ((uint64_t) state & 0xFFFFFFFFFFFFF000);
	int idx = ((uint64_t) state & 0xFFF) / 512;

	page->used &= ~(1 << idx);
	irq_unlock(lock);
}
