#include <ringbuffer.h>

void ringbuffer_init(ringbuffer_t* rb, char* buffer, size_t size)
{
	rb->buffer = buffer;
	rb->head = 0;
	rb->tail = 0;
	rb->size = size;
	rb->mask = size - 1;
}

int ringbuffer_push(ringbuffer_t* rb, char byte)
{
	if((rb->head - rb->tail) == rb->size) return -1; // Should just start over but this implementation is basic for now
	rb->buffer[rb->head & rb->mask] = byte;
	rb->head++;
	return 0;
}

int ringbuffer_pop(ringbuffer_t* rb, char* byte)
{
	if(ringbuffer_empty(rb)) return -1;

	*byte = rb->buffer[rb->tail & rb->mask];
	rb->tail++;
	return 0;
}

int ringbuffer_empty(ringbuffer_t* rb)
{
	return rb->head == rb->tail;
}
