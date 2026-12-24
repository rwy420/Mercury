#include <stacktrace.h>
#include <panic.h>
#include <vm.h>
#include <faults.h>
#include <vesa.h>
#include <multitasking.h>
#include <printf.h>
#include <memory/gdt.h>

extern volatile Task* g_current_task;

void handle_de(CPUState* cpu)
{
	terminate_or_panic("DIVISION ERROR", cpu);
}
void handle_db(CPUState* cpu)
{
	terminate_or_panic("DEBUG FAULT", cpu);
}

void handle_nmi(CPUState* cpu)
{
	terminate_or_panic("NON MASKABLE INTERRUPT", cpu);
}

void handle_bp(CPUState* cpu)
{
	terminate_or_panic("BREAKPOINT", cpu);
}

void handle_of(CPUState* cpu)
{
	terminate_or_panic("OVERFLOW EXCEPTION", cpu);
}

void handle_br(CPUState* cpu)
{
	terminate_or_panic("BOUND RANGE EXCEEDED", cpu);
}

void handle_ud(CPUState* cpu)
{
	terminate_or_panic("INVALID OPCODE", cpu);
}

void handle_nm(CPUState* cpu)
{
	terminate_or_panic("DEVICE NOT AVAILABLE", cpu);
}

void handle_df(CPUState* cpu)
{
	terminate_or_panic("DOUBLE FAULT", cpu);
}

void handle_ts(CPUState* cpu)
{
	terminate_or_panic("INVALID TSS", cpu);
}

void handle_np(CPUState* cpu)
{
	terminate_or_panic("SEGMENT NOT PRESENT", cpu);
}

void handle_ss(CPUState* cpu)
{
	terminate_or_panic("STACK SEGMENT FAULT", cpu);
}

void handle_gp(CPUState* cpu)
{
	terminate_or_panic("GENERAL PROTECTION FAULT", cpu);
}

void handle_pf(CPUState* cpu)
{
	uint64_t address = 0;
	__asm__ __volatile__("mov %%CR2, %0" : "=r" (address));

	dbgprintf("Page fault at address 0x%x error: 0x%x\n", address, cpu->error_code);

	if(!(cpu->error_code & 0x1)) dbgprintf(" - Not present\n");
	if(cpu->error_code & 0x2) dbgprintf(" - Write\n");
	if(cpu->error_code & 0x4) dbgprintf(" - User\n");
	if(cpu->error_code & 0x8) dbgprintf(" - Reserved bit voilation\n");
	if(cpu->error_code & 0x10) dbgprintf(" - Instruction fetched\n");

	terminate_or_panic("PAGE FAULT", cpu);
}

void handle_mf(CPUState* cpu)
{
	terminate_or_panic("X87 FLOATING POINT EXCEPTION", cpu);
}

void handle_ac(CPUState* cpu)
{
	terminate_or_panic("ALIGNMENT CHECK", cpu);
}

void handle_mc(CPUState* cpu)
{
	terminate_or_panic("MACHINE CHECK", cpu);
}

void handle_xm(CPUState* cpu)
{
	terminate_or_panic("SIMD FLOATING POINT EXCEPTION", cpu);
}

void handle_ve(CPUState* cpu)
{
	terminate_or_panic("VIRTUALIZATION EXCEPTION", cpu);
}

void handle_cp(CPUState* cpu)
{
	terminate_or_panic("CONTROL PROTECTION EXCEPTION", cpu);
}

void handle_hv(CPUState* cpu)
{
	terminate_or_panic("HYPERVISOR COMMUNICATION EXCEPTION", cpu);
}

void handle_vc(CPUState* cpu)
{
	terminate_or_panic("VMM COMMUNICATION EXCEPTION", cpu);
}

void handle_sx(CPUState* cpu)
{
	terminate_or_panic("SECURITY EXCEPTION", cpu);
}

void terminate_or_panic(const char* reason, CPUState* cpu)
{
	int task = (!(g_current_task->flags & TASK_KERNEL) || cpu->cs == USER_CODE_SEGMENT);

	dbgprintf("Exception at 0x%x\n", cpu->rip);

	//if(!task) vesa_clear();
	//if(cpu->cs == KERNEL_CODE_SEGMENT) stack_trace(cpu);

	/*if(task)
	{
		kill_task(g_current_task);
		kprintf("%s (Task terminated)\n", reason);
		__asm__("int $0x81");
	}*/

	for(;;) __asm__("cli; hlt");

	//panic(reason, cpu);
}

