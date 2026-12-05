#ifndef __MERCURY__IRQLOCK_H
#define __MERCURY__IRQLOCK_H

#include <types.h>

static inline uint32_t irq_lock()
{
	uint32_t f;
	__asm__ volatile("pushfl; popl %0; cli" : "=r" (f) :: "memory");
	return f;
}

static inline void irq_unlock(uint32_t f)
{
	__asm__ volatile("pushl %0; popfl" :: "r" (f) : "memory", "cc");
}

#endif
