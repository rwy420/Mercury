#ifndef __MERCURY__RINGBUFFER_H
#define __MERCURY__RINGBUFFER_H

#include <types.h>

typedef struct 
{
	char* buffer;
	volatile uint32_t head;
	volatile uint32_t tail;
	uint32_t size; // Must be power of 2
	uint32_t mask;
} ringbuffer_t;

void ringbuffer_init(ringbuffer_t* rb, char* buffer, size_t size);
int ringbuffer_push(ringbuffer_t* rb, char byte);
int ringbuffer_pop(ringbuffer_t* rb, char* byte);
int ringbuffer_empty(ringbuffer_t* rb);

#endif
