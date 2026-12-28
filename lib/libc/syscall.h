#ifndef __SYSCALL_H
#define __SYSCALL_H

#include "types.h"

static inline int64_t syscall(int64_t n, int64_t a1, int64_t a2, int64_t a3, int64_t a4, int64_t a5)
{
	register long r10 __asm__("r10") = a4;
	register long r8 __asm__("r8") = a5;

	int64_t ret;
	__asm__ volatile("syscall" : "=a"(ret)
		: "a"(n), "D"(a1), "S"(a2), "d"(a3), "r" (r10), "r" (r8)
		: "rcx", "r11", "memory");
	
	return ret;
}

#endif
