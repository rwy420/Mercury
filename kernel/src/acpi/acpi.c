#include <acpi/acpi.h>
#include <acpi/rsdt.h>
#include <acpi/fadt.h>
#include <acpi/madt.h>
#include <memory/paging.h>
#include <string.h>
#include <vm.h>

static RSDP* rsdp; 
static RSDT* rsdt;
static FADT* fadt;
static MADT* madt;

static int look_for_rsdp(uint64_t start, uint64_t limit)
{
	RSDP* current;

	for(uint64_t i = start; i < limit; i += 0x10)
	{
		current = (RSDP*) i;
		if(!memcmp(current->signature, RSDP_SIG, 8))
		{
			rsdp = current;
			return 0;
		}
	}

	return -1;
}

static int confirm_header(void* header, int nbytes)
{
	uint8_t sum = 0;

	for(int i = 0; i < nbytes; i++)
	{
		sum += ((uint8_t*) header)[i];
	}

	return (sum == 0);
}

static int rsdp_locate()
{
	int err = look_for_rsdp(0x410, 0x1410);
	if(err) err = look_for_rsdp(0xE0000, 0xFFFFF);

	if(err) return -1;
	if(!confirm_header(rsdp, 20)) return -1;

	return 0;
}

static int acpi_get_tables()
{
	rsdt = (RSDT*) PHYS_TO_VIRT(rsdp->rsdt_address);
	if(!confirm_header(&rsdt->header, rsdt->header.length)) return -1;

	int num_entries = (rsdt->header.length - sizeof(SDTHeader)) / 4;

	RSDT* current;
	for(int i = 0; i < num_entries; i++)
	{
		current = (RSDT*) PHYS_TO_VIRT(rsdt->entries[i]);
		if(!confirm_header(&current->header, current->header.length)) continue;

		switch(*(uint32_t*) current->header.signature)
		{
			case MADT_SIG:
				madt = (MADT*) current;
				break;

			case FADT_SIG:
				fadt = (FADT*) current;
				break;

			default:
				break;
		}
	}

	return 0;
}

int acpi_init()
{
	if(rsdp_locate()) return -1;
	if(acpi_get_tables()) return -1;

	return 0;
}
