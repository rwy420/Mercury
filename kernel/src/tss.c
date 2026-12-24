#include <tss.h>
#include <memory/gdt.h>
#include <memory/layout.h>

extern uint64_t gdt[7];
extern uint64_t* stack_top;
TSS g_tss;

void install_tss()
{
	g_tss.rsp[0] = (uint64_t) stack_top + KERNEL_VADDR;
	g_tss.iobp = sizeof(TSS);

	uint64_t base = (uint64_t) &g_tss;
	uint32_t limit = sizeof(TSS) - 1;

	gdt[5] = (limit & 0xFFFF)
		| ((base & 0xFFFFFF) << 16)
		| (0x89ULL << 40)
        	| ((uint64_t)((limit >> 16) & 0xF) << 48)
		| (((base >> 24) & 0xFF) << 56);
	gdt[6] = base >> 32;

	__asm__ volatile("ltr %0" :: "r" ((uint16_t) TSS_SEGMENT));
}
