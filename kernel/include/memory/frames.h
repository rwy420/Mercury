#ifndef __MERCURY__MEMORY__FRAMES_H
#define __MERCURY__MEMORY__FRAMES_H

#define NUM_FRAMES 0x40000
#define FRAME_SIZE 0x1000
#define FRAME_ALLOCATOR_START 0x40000000ULL

#include <types.h>

void* alloc_frame();
void free_frame(void* frame);
void* alloc_frames(size_t count);
void free_frames(void* frame, size_t count);

#endif
