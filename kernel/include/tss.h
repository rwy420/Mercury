#ifndef __MERCURY__TSS_H
#define __MERCURY__TSS_H

#include <types.h> 

typedef struct
{
	uint32_t reserved0;
	uint64_t rsp[3];
	uint64_t reserved1;
	uint64_t ist[7];
	uint64_t reserved2;
	uint16_t reserved3;
	uint16_t iobp;
} __attribute__((packed)) TSS;

void install_tss();

#endif 
