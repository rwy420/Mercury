#ifndef __MERCURY__ACPI__ACPI_H
#define __MERCURY__ACPI__ACPI_H

#include <types.h>

typedef struct
{
	char signature[8];
	uint8_t checksum;
	char oem_id[6];
	uint8_t revision;
	uint32_t rsdt_address;
} RSDP;

typedef struct
{
	char signature[8];
	uint8_t checksum;
	char oem_id[6];
	uint8_t revision;
	uint32_t rsdt_address;

	uint32_t length;
	uint64_t xsdt_address;
	uint8_t extended_checksum;
	uint8_t reserved[3];
} XSDP;

int acpi_init();

#endif
