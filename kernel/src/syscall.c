#include <syscall.h>
#include <hardware/interrupts.h>
#include <printf.h>

syscall_t handlers[256];

void syscall(CPUState* cpu)
{
	uint32_t syscall = cpu->rax;

	if(!handlers[syscall])
	{
		kprintf("Unhandled syscall 0x%x\n", syscall);
		return;
	}

	cpu->rax = handlers[syscall](cpu);
}

void register_syscall_handler(uint32_t syscall, syscall_t handler)
{
	if(syscall <= 0xFF) handlers[syscall] = handler;
}
