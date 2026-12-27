#include "hardware/pic.h"
#include <hardware/apic.h>
#include <memory/paging.h>
#include <timer.h>
#include <cpuid.h>
#include <vm.h>

static uint64_t lapic_base;
extern uint64_t ioapic_base;

static inline int lapic_available()
{
	return (cpuid_d(1) & CPUID_FEAT_APIC);
}

static uint32_t get_lapic_base()
{
	uint32_t base;
    	__asm__ volatile ("rdmsr" : "=a"(base) : "c" (0x1B));

   	return (base & 0xFFFFF000);
}

static void set_lapic_base()
{
	uint32_t base = (VIRT_TO_PHYS(lapic_base) & 0xFFFF0000) | 0x800;
	__asm__ volatile ("wrmsr" :: "c" (0x1B), "a" (base), "d" (0) : "memory");
}

static uint32_t lapic_read(uint32_t reg)
{
	return *(volatile uint32_t*)(lapic_base + reg);
}

static void lapic_write(uint32_t reg, uint32_t data)
{
	*(volatile uint32_t*)(lapic_base + reg) = data;
}

static void ioapic_write(uint8_t reg, uint32_t data)
{
	*(volatile uint32_t*)(ioapic_base + 0x00) = reg;
	*(volatile uint32_t*)(ioapic_base + 0x10) = data;
}

void ioapic_route(uint32_t pin, uint8_t vector, uint8_t apic_id)
{
	ioapic_write(0x11 + 2 * pin, (uint32_t) apic_id << 24);
	ioapic_write(0x10 + 2 * pin, vector);
}

static uint32_t lapic_calibrate()
{
	uint16_t pit_count = 11932;

	lapic_write(LAPIC_DIV_CONFIG, 0x3); 
	lapic_write(LAPIC_LVT_TIMER, 0x1000 | 0x20);

	// Use PIT to determine how many bus ticks have happened within 10ms
	outb(0x61, (inb(0x61) & ~0x02) | 0x01);
	outb(0x43, 0xB0);
	outb(0x42, pit_count & 0xFF);
	outb(0x42, pit_count >> 8);

	lapic_write(LAPIC_INIT_COUNT, 0xFFFFFFFF);

	while(!(inb(0x61) & 0x20));
	
	return 0xFFFFFFFF - lapic_read(LAPIC_CURR_COUNT);
}

int enable_local_apic()
{
	if(!lapic_available()) return -1;
	
	lapic_base = PHYS_TO_VIRT(get_lapic_base());
	if(!lapic_base) return -1;

	pic_disable();

	set_lapic_base();

	lapic_write(LAPIC_SPURIOUS_INT_VEC, lapic_read(LAPIC_SPURIOUS_INT_VEC) | 0x100);

	lapic_write(LAPIC_TPR, 0);

	uint32_t ticks = (lapic_calibrate() * 100) / TIMER_HZ;

	lapic_write(LAPIC_LVT_TIMER, 0x20000 | 0x20);
	lapic_write(LAPIC_INIT_COUNT, ticks);

	ioapic_route(1, 0x21, 0 /*//FIXME: simply assuming the boot CPU is 0*/);

	return 0;
}

void apic_confirm()
{
	if(lapic_base) lapic_write(LAPIC_EOI, 0);
}
