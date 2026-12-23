#include <memory/paging.h>
#include <memory/heap.h>
#include <string.h>
#include <irqlock.h>

extern PML4T* g_kernel_pmlt4;

MemoryChunk* first;

int heap_init(size_t start, size_t size)
{
	if(size < sizeof(MemoryChunk))
	{
        	first = 0;
    	}
	else
	{
		first = (MemoryChunk*) start;

		first->allocated = 0;
		first->prev = 0;
		first->next = 0;
		first->size = size - sizeof(MemoryChunk);
    	}

	map_area(g_kernel_pmlt4, start, start, P_PRESENT | P_RW, size / PAGE_SIZE);

	return 0;
}
        
void* kmalloc(size_t size)
{
	uint32_t lock = irq_lock();

	MemoryChunk* result = 0;
    
    	for(MemoryChunk* chunk = first; chunk != 0 && result == 0; chunk = chunk->next)
        	if(chunk->size > size && !chunk->allocated)
        		result = chunk;
        
	if(result == 0)
        	return 0;
    
	if(result->size >= size + sizeof(MemoryChunk) + 1)
	{
		MemoryChunk* temp = (MemoryChunk*)((size_t) result + sizeof(MemoryChunk) + size);
	
		temp->allocated = 0;
		temp->size = result->size - size - sizeof(MemoryChunk);
		temp->prev = result;
		temp->next = result->next;
		if(temp->next != 0)
			temp->next->prev = temp;
        	
		result->size = size;
		result->next = temp;
    	}
    
	result->allocated = 1;
	irq_unlock(lock);
	return (void*)(((size_t)result) + sizeof(MemoryChunk));
}

void kfree(void* ptr)
{
	uint32_t lock = irq_lock();

	MemoryChunk* chunk = (MemoryChunk*)((size_t)ptr - sizeof(MemoryChunk));
    
	chunk -> allocated = 0;
    
	if(chunk->prev != 0 && !chunk->prev->allocated)
    	{
		chunk->prev->next = chunk->next;
        	chunk->prev->size += chunk->size + sizeof(MemoryChunk);
        	if(chunk->next != 0)
            		chunk->next->prev = chunk->prev;
        
		chunk = chunk->prev;
    	}
    
	if(chunk->next != 0 && !chunk->next->allocated)
    	{
		chunk->size += chunk->next->size + sizeof(MemoryChunk);
		chunk->next = chunk->next->next;
		if(chunk->next != 0)
			chunk->next->prev = chunk;
	}
   
	irq_unlock(lock);
}

void* kmalloc_aligned(size_t alignment, size_t size)
{
	void* ptr = kmalloc(alignment + size + sizeof(void*));
	uint32_t* aligned = (uint32_t*) ALIGN_UP((uint32_t) ptr, alignment);
	aligned[-1] = (uint32_t) ptr;

	return aligned;
}

void kfree_aligned(void* pointer)
{
	uint32_t* aligned = pointer;
	void* chunk = (void*) aligned[-1];
	kfree(chunk);
}
