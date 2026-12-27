#ifndef __MERCURY__ACPI__MADT_H
#define __MERCURY__ACPI__MADT_H

#define MADT_LAPIC 			0
#define MADT_IOAPIC 			1
#define MADT_IOAPIC_INT_SRC_OVERRIDE 	2
#define MADT_IOAPIC_NMI_SRC 		3
#define MADT_IOAPIC_NMI 		4	
#define MADT_IOAPIC_ADDR_OVERRIDE 	5
#define MADT_L_X2_APIC 			9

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
	uint8_t acpi_processor_id;
	uint8_t apic_id;
	uint32_t flags;
} MADTLAPIC;

typedef struct
{
	MADTEntryHeader header;
	uint8_t id;
	uint8_t reserved;
	uint32_t address;
	uint32_t global_system_interrupt_base;
} MADTIOAPIC;

typedef struct
{
	MADTEntryHeader header;
	uint8_t bus_src;
	uint8_t irq_src;
	uint32_t global_system_interrupt;
	uint16_t flags;
} MADTIOAPICINTSRCOVERRIDE; // What a name...

typedef struct
{
	MADTEntryHeader header;
	uint8_t acpi_processor_id;
	uint16_t flags;
	uint8_t l_int;
} MADTIOAPICNMI;

#endif
