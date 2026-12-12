#ifndef __MERCURY__STACKTRACE_H
#define __MERCURY__STACKTRACE_H

#define STACK_TRACE_MAX_DEPTH 0x10

#include <hardware/interrupts.h>

typedef struct
{
	uint32_t ebp;
	uint32_t ret;
} StackFrame;

void stack_trace(CPUState* cpu);

#endif
