#include <panic.h>
#include <vm.h>
#include <faults.h>
#include <vesa.h>
#include <multitasking.h>
#include <printf.h>

extern volatile Task* g_current_task;

void handle_de(CPUState* cpu)
{
	terminate_or_panic("DIVISION ERROR", cpu);
}
void handle_db(CPUState* cpu);
void handle_nmi(CPUState* cpu);
void handle_bp(CPUState* cpu);
void handle_of(CPUState* cpu);
void handle_br(CPUState* cpu);

void handle_ud(CPUState* cpu)
{
	terminate_or_panic("INVALID OPCODE", cpu);
}

void handle_nm(CPUState* cpu);
void handle_df(CPUState* cpu);
void handle_ts(CPUState* cpu);
void handle_np(CPUState* cpu);
void handle_ss(CPUState* cpu);

void handle_gp(CPUState* cpu)
{
	terminate_or_panic("GENERAL PROTECTION FAULT", cpu);
}

void handle_pf(CPUState* cpu)
{
	uint32_t address = 0;
	__asm__ __volatile__("movl %%CR2, %0" : "=r" (address));

	dbgprintf("Page fault at address 0x%x error: 0x%x\n", address, cpu->error_code);

	if(!(cpu->error_code & 0x1)) dbgprintf(" - Not present\n");
	if(cpu->error_code & 0x2) dbgprintf(" - Write\n");
	if(cpu->error_code & 0x4) dbgprintf(" - User\n");
	if(cpu->error_code & 0x8) dbgprintf(" - Reserved bit voilation\n");
	if(cpu->error_code & 0x10) dbgprintf(" - Instruction fetched\n");

	terminate_or_panic("PAGE FAULT", cpu);
}

void handle_mf(CPUState* cpu);
void handle_ac(CPUState* cpu);
void handle_mc(CPUState* cpu);
void handle_xm(CPUState* cpu);
void handle_ve(CPUState* cpu);
void handle_cp(CPUState* cpu);
void handle_hv(CPUState* cpu);
void handle_vc(CPUState* cpu);
void handle_sx(CPUState* cpu);

void terminate_or_panic(const char* reason, CPUState* cpu)
{
	if(!(g_current_task->flags & TASK_KERNEL))
	{
		g_current_task->state = TASK_TERMINATED;
		kprintf("%s (Task terminated)\n", reason);
		__asm__("int $0x20"); // yield to stop the execution of the terminated task right here
	}

	panic(reason, cpu);
}

