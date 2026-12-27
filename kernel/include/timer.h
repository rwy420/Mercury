#ifndef __MERCURY__TIMER_H
#define __MERCURY__TIMER_H

#define TIMER_HZ 250

#include <hardware/interrupts.h>
#include <types.h>

uint64_t timer_handle_interrupt(uint64_t esp);
void timer_set_schedule(int enable);

#endif
