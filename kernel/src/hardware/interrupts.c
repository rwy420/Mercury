#include <types.h>
#include <memory/gdt.h>
#include <string.h>
#include <hardware/interrupts.h>
#include <hardware/pic.h>
#include <hardware/apic.h>
#include <syscall.h>
#include <multitasking.h>
#include <timer.h>
#include <user.h>

extern volatile Task* g_current_task;

static IDTDescriptor idt_descriptors[256] = {0x00};
static IDT idt;
static isr_t interrupt_handers[256];

uint16_t hardware_interrupt_offset = 0x20;

void register_interrupt_handler(uint8_t n, isr_t handler)
{
	interrupt_handers[n] = handler;
}

static void interrupts_init_descriptor(uint32_t index, uint64_t address, uint8_t attributes)
{
	idt_descriptors[index].isr_low = address & 0xFFFF;
	idt_descriptors[index].kernel_cs = 0x08;
	idt_descriptors[index].ist = 0;
	idt_descriptors[index].attributes = attributes;
	idt_descriptors[index].isr_mid = (address >> 16) & 0xFFFF;
	idt_descriptors[index].isr_high = (address >> 32) & 0xFFFFFFFF;
	idt_descriptors[index].reserved = 0;
}

void install_idt()
{
	memset(interrupt_handers, 0, sizeof(interrupt_handers));

	interrupts_init_descriptor(0x00, (uint64_t) handle_irq_00, 0xEE);
	interrupts_init_descriptor(0x01, (uint64_t) handle_irq_01, 0xEE);
	interrupts_init_descriptor(0x02, (uint64_t) handle_irq_02, 0xEE);
	interrupts_init_descriptor(0x03, (uint64_t) handle_irq_03, 0xEE);
	interrupts_init_descriptor(0x04, (uint64_t) handle_irq_04, 0xEE);
	interrupts_init_descriptor(0x05, (uint64_t) handle_irq_05, 0xEE);
	interrupts_init_descriptor(0x06, (uint64_t) handle_irq_06, 0xEE);
	interrupts_init_descriptor(0x07, (uint64_t) handle_irq_07, 0xEE);
	interrupts_init_descriptor(0x08, (uint64_t) handle_irq_08, 0xEE);
	interrupts_init_descriptor(0x0A, (uint64_t) handle_irq_10, 0xEE);
	interrupts_init_descriptor(0x0B, (uint64_t) handle_irq_11, 0xEE);
	interrupts_init_descriptor(0x0C, (uint64_t) handle_irq_12, 0xEE);
	interrupts_init_descriptor(0x0D, (uint64_t) handle_irq_13, 0xEE);
	interrupts_init_descriptor(0x0E, (uint64_t) handle_irq_14, 0xEE);
	interrupts_init_descriptor(0x10, (uint64_t) handle_irq_16, 0xEE);
	interrupts_init_descriptor(0x11, (uint64_t) handle_irq_17, 0xEE);
	interrupts_init_descriptor(0x12, (uint64_t) handle_irq_18, 0xEE);
	interrupts_init_descriptor(0x13, (uint64_t) handle_irq_19, 0xEE);
	interrupts_init_descriptor(0x14, (uint64_t) handle_irq_20, 0xEE);
	interrupts_init_descriptor(0x15, (uint64_t) handle_irq_21, 0xEE);
	interrupts_init_descriptor(0x1C, (uint64_t) handle_irq_28, 0xEE);
	interrupts_init_descriptor(0x1D, (uint64_t) handle_irq_29, 0xEE);
	interrupts_init_descriptor(0x1E, (uint64_t) handle_irq_30, 0xEE);

	interrupts_init_descriptor(0x20, (uint64_t) handle_irq_32, 0xEF/* Trap gate*/);
	interrupts_init_descriptor(0x21, (uint64_t) handle_irq_33, 0xEF);
	interrupts_init_descriptor(0x80, (uint64_t) handle_irq_128, 0xEF);
	interrupts_init_descriptor(0x81, (uint64_t) handle_irq_129, 0xEF);

	pic_remap(0x20, 0x28);

	idt.limit = (uint16_t) sizeof(IDTDescriptor) * 256 - 1;
	idt.base = ( (uint64_t) &idt_descriptors);
	__asm__ volatile("lidt %0; sti;" : : "m" (idt));	
}

uint64_t interrupt_handler(uint64_t rsp)
{
	smap_clear_ac();
	CPUState* cpu_state = (CPUState*) rsp;		
	g_current_task->kernel_esp = rsp;
	uint64_t interrupt = cpu_state->interrupt;

	if(interrupt == 0x20) rsp = timer_handle_interrupt(rsp);
	else if(interrupt == 0x81) rsp = schedule(rsp, 1); 

	if(interrupt_handers[interrupt] != 0x00)
	{
		interrupt_handers[interrupt](cpu_state);
	}

	if(hardware_interrupt_offset <= interrupt && interrupt < hardware_interrupt_offset + 16)
	{
		//apic_confirm();
	}

	return rsp;
}
