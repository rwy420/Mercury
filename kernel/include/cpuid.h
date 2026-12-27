#ifndef __MERCURY__CONSOLE_H
#define __MERCURY__CONSOLE_H

#include <types.h>

static inline uint32_t cpuid_b(int code)
{
	uint32_t b;
	__asm__ volatile("cpuid" : "=b" (b) : "a" (code) : "ecx", "edx");
	return b;
}

#endif
