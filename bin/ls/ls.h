#ifndef __LS_H
#define __LS_H

#include <types.h>

typedef struct
{
	uint64_t ino;
	uint64_t off;
	uint16_t reclen;
	uint8_t type;
	char name[];
} DirEnt;

#endif
