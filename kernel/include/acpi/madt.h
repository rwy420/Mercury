#ifndef __MERCURY__ACPI__MADT_H
#define __MERCURY__ACPI__MADT_H

#include <types.h>
#include <acpi/rsdt.h>

typedef struct
{
	SDTHeader header;
	
	uint32_t local_apic_address;
	uint32_t flags;

	uint8_t entries[];
} MADT;

typedef struct
{
	uint8_t type;
	uint8_t length;
} MADTEntryHeader;

typedef struct
{
	MADTEntryHeader header;
	uint8_t id;
	uint8_t reserved;
	uint32_t address;
	uint32_t global_system_interrupt_base;
} MADTIOAPIC;

#endif
