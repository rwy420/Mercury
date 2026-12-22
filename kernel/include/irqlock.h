#ifndef __MERCURY__IRQLOCK_H
#define __MERCURY__IRQLOCK_H

#include <types.h>

static inline uint32_t irq_lock()
{
	uint64_t f;
	__asm__ volatile("pushf; pop %0; cli" : "=r" (f) :: "memory");
	return f;
}

static inline void irq_unlock(uint64_t f)
{
	__asm__ volatile("push %0; popf" :: "r" (f) : "memory", "cc");
}

#endif
