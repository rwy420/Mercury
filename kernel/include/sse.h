#ifndef __MERCURY__SSE_H
#define __MERCURY__SSE_H

#include <types.h>

//I'll use a bitmap-based cheap and easy allocator for allocating FPU state regions but this should be replaced by a slab allocator...
typedef struct FPUStatePage
{
	struct FPUStatePage* next;
	uint8_t used;
} FPUStatePage;

void* alloc_fpu_state();
void free_fpu_state(void* state);

#endif
