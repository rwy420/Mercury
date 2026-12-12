#include <stacktrace.h>
#include <printf.h>

extern uint32_t kernel_start_address;
extern uint32_t kernel_end_address;

void stack_trace(CPUState* cpu)
{
	StackFrame* frame;
	__asm__ volatile("movl %%ebp, %0" : "=r" (frame));

	kprintf("start: %x, end %x", kernel_start_address, kernel_end_address);

	for(int i = 0; i < STACK_TRACE_MAX_DEPTH; i++)
	{
		if(frame->ret < kernel_start_address || frame->ret > kernel_end_address) break;

		kprintf("TRACE RET: 0x%x\n", frame->ret);
	
		frame = (StackFrame*) frame->ebp;
	}
}
