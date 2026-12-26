#ifndef __MERCURY__ACPI__RSDT_H
#define __MERCURY__ACPI__RSDT_H

#define RSDP_SIG "RSD PTR "

#define MADT_SIG 0x43495041 // "APIC": Multiple APIC Descriptor table aka MADT
#define FADT_SIG 0x50434146 // "FACP": Fixed ACPI Descriptor table aka FADT

#include <types.h>

typedef struct
{
	char signature[4];
	uint32_t length;
	uint8_t revision;
	uint8_t checksum;
	char oem_id[6];
	char oem_table_id[8];
	uint32_t oem_revision;
	uint32_t creator_id;
	uint32_t creator_revision;
} SDTHeader;

typedef struct
{
	SDTHeader header;
	uint32_t entries[];
} RSDT;

#endif
