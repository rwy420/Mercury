#ifndef __MERCURY__DEV_H
#define __MERCURY__DEV_H

#define MAX_DEV_NUM 0x10

#define TIOCGWINSZ 0x5413

#include <types.h>
#include <hardware/interrupts.h>

typedef enum
{
	DEV_CHAR,
	DEV_BLK
} DEVICE_TYPE;

typedef struct
{
	char name[16];
	uint32_t attributes;
	void* data;
} Device;

int device_register(Device* device);
void gen_drive_name(char* name);

int syscall_ioctl(CPUState* cpu);

#endif
