#ifndef __MERCURY__MEMORY__GDT_H
#define __MERCURY__MEMORY__GDT_H

#define KERNEL_CODE_SEGMENT		0x08
#define KERNEL_DATA_SEGMENT		0x10
#define USER_CODE_SEGMENT		0x23
#define USER_DATA_SEGMENT		0x1b
#define TSS_SEGMENT			0x28

#include <types.h>

typedef struct
{
	uint16_t limit;
	uint64_t base;
} __attribute__((packed)) GDT;

void gdt_reload();

#endif
