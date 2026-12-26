#ifndef __MERCURY__ACPI__FADT_H
#define __MERCURY__ACPI__FADT_H

#include <types.h>
#include <acpi/rsdt.h>

typedef struct
{
	uint8_t address_space;
	uint8_t bit_width;
	uint8_t bit_off;
	uint8_t access_size;
	uint64_t address;
} GenericAddrStruct;

typedef struct
{
	SDTHeader header;
	uint32_t firmware_ctrl;
	uint32_t dsdt;

	uint8_t reserved0;

	uint8_t prefered_power_management_profile;
	uint16_t sci_interrupt;
	uint32_t smi_cmd_port;
	uint8_t acpi_enable;
	uint8_t acpi_disable;
	uint8_t s4bios_req;
	uint8_t pstate_ctrl;
	uint32_t pm1a_event_block;
	uint32_t pm1b_event_block;
	uint32_t pm1a_ctrl_block;
	uint32_t pm1b_ctrl_block;
	uint32_t pm2_crtl_block;
	uint32_t pm_timer_block;
	uint32_t gpe0_block;
	uint32_t gpe1_block;
	uint8_t pm1_event_len;
	uint8_t pm1_ctrl_len;
	uint8_t pm2_ctrl_len;
	uint8_t pm_timer_len;
	uint8_t gpe0_len;
	uint8_t gpe1_len;
	uint8_t gpe1_base;
	uint8_t cstate_ctrl;
	uint16_t worst_c2_latency;
	uint16_t worst_c3_latency;
	uint16_t flush_size;
	uint16_t flush_stride;
	uint8_t duty_off;
	uint8_t duty_width;
	uint8_t day_alarm;
	uint8_t month_alarm;
	uint8_t century;

	uint16_t boot_arch_flags;

	uint8_t reserved1;
	uint32_t flags;

	GenericAddrStruct reset_reg;

	uint8_t reset_value;
	uint8_t reserved2[3];

	uint64_t x_firmware_control;
	uint64_t x_dsdt;

	GenericAddrStruct x_pm1a_event_block;
	GenericAddrStruct x_pm1b_event_block;
	GenericAddrStruct x_pm1a_ctrl_block;
	GenericAddrStruct x_pm1b_ctrl_block;
	GenericAddrStruct x_pm2_ctrl_block;
	GenericAddrStruct x_pm_timer_block;
	GenericAddrStruct x_gpe0_block;
	GenericAddrStruct x_gpe1_block;
} FADT;

#endif
