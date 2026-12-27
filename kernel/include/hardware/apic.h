#ifndef __MERCURY__HARDWARE__APIC_H
#define __MERCURY__HARDWARE__APIC_H

#define CPUID_FEAT_APIC 1 << 9

#define LAPIC_ID 		0x20
#define LAPIC_VER 		0x30
#define LAPIC_TPR 		0x80 // Task Priority Register
#define LAPIC_ABR 		0x90 // Arbitration Priority Register
#define LAPIC_PPR 		0xA0 // Processor Priority Register
#define LAPIC_EOI 		0xB0
#define LAPIC_RRD 		0xC0 // Remote Read Register
#define LAPIC_LOG_DEST 		0xD0
#define LAPIC_DEST_FORMAT 	0xE0
#define LAPIC_SPURIOUS_INT_VEC 	0xF0

#define LAPIC_LVT_TIMER 	0x320
#define LAPIC_INIT_COUNT 	0x380
#define LAPIC_CURR_COUNT 	0x390
#define LAPIC_DIV_CONFIG 	0x3E0

#include <types.h>

int enable_local_apic();
void apic_confirm();

#endif
