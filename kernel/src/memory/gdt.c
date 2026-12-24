#include <memory/gdt.h>
#include <memory/paging.h>
#include <types.h>

extern uint64_t gdt[7];

void gdt_reload()
{
	GDT v_gdt = { sizeof(gdt) - 1, (uint64_t) PHYS_TO_VIRT((uint64_t) &gdt)};
	
	__asm__ volatile("lgdt %0" :: "m" (v_gdt));
	__asm__ volatile(
		"push $0x08\n"
		"lea 1f(%%rip), %%rax\n"
		"push %%rax\n"
		"lretq\n"
		"1:\n"
		"mov $0x10, %%ax\n"
		"mov %%ax, %%ds\n"
		"mov %%ax, %%es\n"
		"mov %%ax, %%ss\n"
        ::: "rax", "memory");
}
