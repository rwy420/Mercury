#include <timer.h>
#include <hardware/apic.h>
#include <multitasking.h>
#include <irqlock.h>

#include <vm.h>

volatile uint64_t g_ms_since_init;
static int pit_schedule;

uint64_t timer_handle_interrupt(uint64_t esp)
{
	uint32_t lock = irq_lock();

	apic_confirm();
	g_ms_since_init += 1000 / TIMER_HZ;

	if(pit_schedule) esp = schedule(esp, 0);

	irq_unlock(lock);

	return esp;
}

void timer_set_schedule(int enable)
{
	pit_schedule = enable;
}
