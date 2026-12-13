#include <panic.h>
#include <hardware/pit.h>
#include <memory/gdt.h>
#include <vesa.h>
#include <printf.h>

void panic(const char* reason, CPUState* cpu)
{
	pit_set_schedule(0);
	vesa_clear();
	kprintf("KERNEL PANIC: %s =(\n", reason);

	if(cpu)
	{
		kprintf("EIP: 0x%x\n", cpu->eip);
		if(cpu->cs == USER_CODE_SEGMENT) kprintf("ESP: 0x%x\n", cpu->esp);
		kprintf("CPU ERROR: 0x%x\n", cpu->error_code);
		kprintf("EFLAGS: 0x%x\n", cpu->eflags);
		kprintf("CS: 0x%x\n", cpu->cs);
		if(cpu->cs == USER_CODE_SEGMENT) kprintf(" SS: 0x%x\n", cpu->ss);
	}

	while(1) __asm__ volatile("cli; hlt");
}
