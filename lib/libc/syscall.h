#ifndef __SYSCALL_H
#define __SYSCALL_H

#include "types.h"

static inline int64_t syscall(int64_t n, int64_t a, int64_t b, int64_t c)
{
	int64_t ret;
	__asm__ volatile("syscall" : "=a"(ret)
		: "a"(n), "D"(a), "S"(b), "d"(c)
		: "rcx", "r11", "memory");
	
	return ret;
}

#endif
