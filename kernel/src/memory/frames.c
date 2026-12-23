#include <memory/heap.h>
#include <memory/frames.h>
#include <memory/layout.h>
#include <string.h>
#include <irqlock.h>
#include <panic.h>

static uint8_t frame_bitmap[NUM_FRAMES / 8];

static inline void set_frame(uint32_t i)
{
	frame_bitmap[i / 8] |= (1 << (i % 8));
}

static inline void clear_frame(uint32_t i)
{
	frame_bitmap[i / 8] &= ~(1 << (i % 8));
}

static inline int frame_used(uint32_t i)
{
	return (frame_bitmap[i / 8] >> (i % 8)) & 1;
}

void* alloc_frame()
{
	uint32_t lock = irq_lock();

	for(uint32_t i = 0; i < NUM_FRAMES; i++)
	{
		if(!frame_used(i))
		{
			set_frame(i);
			irq_unlock(lock);
			return (void*) (FRAME_ALLOCATOR_START + i * FRAME_SIZE); 
		}
	}

	irq_unlock(lock);
	return 0;
}

void free_frame(void* frame)
{
	uint32_t index = ((uint32_t) frame - FRAME_ALLOCATOR_START) / FRAME_SIZE;
	clear_frame(index);
}

void* alloc_frames(size_t count)
{
	if (count == 0 || count > NUM_FRAMES) return 0;

	uint32_t lock = irq_lock();

	for (uint32_t i = 0; i <= NUM_FRAMES - count; i++) 
	{
		int found = 1;

		for (uint32_t j = 0; j < count; j++)
		{
			if (frame_used(i + j))
			{
				found = 0;
				i += j;
				break;
			}
		}

		if (found) 
		{
			for (uint32_t j = 0; j < count; j++) set_frame(i + j);

			irq_unlock(lock);
			return (void*)(FRAME_ALLOCATOR_START + i * FRAME_SIZE);
		}
	}

	irq_unlock(lock);
	return 0;
}

void free_frames(void* frame, size_t count)
{
	uint32_t index = ((uint32_t) frame - FRAME_ALLOCATOR_START) / FRAME_SIZE;

	for(uint32_t i = 0; i  < count; i++) clear_frame(index + i);
}
