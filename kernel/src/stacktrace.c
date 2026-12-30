#include <stacktrace.h>
#include <printf.h>
#include <multiboot.h>

extern uint32_t kernel_start_address;
extern uint32_t kernel_end_address;

void stack_trace(CPUState* cpu)
{
	StackFrame* frame = (StackFrame*) cpu->rbp;
//	__asm__ volatile("mov %%rbp, %0" : "=r" (frame));

	kprintf("\nKernel Stacktrace: (Exception at 0x%x)\n", cpu->rip);

	for(int i = 0; i < STACK_TRACE_MAX_DEPTH; i++)
	{
		if(frame->ret < kernel_start_address || frame->ret > kernel_end_address)
		{
			kprintf("'???' <0x%X>\n", frame->ret);
			break;
		}

		char* sym = 0;//mb_get_next_kernel_sym(frame->ret);

		if(!sym) sym = "'???'";
		if(sym )kprintf("'%s' <0x%x>\n", sym, frame->ret);

		frame = (StackFrame*) frame->ebp;
	}
}
