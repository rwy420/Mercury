#ifndef __LS_H
#define __LS_H

#define MAX_DIRENT_COUNT 0x20

#include <types.h>

typedef struct
{
	uint64_t ino;
	int dirent_size;
	char name[];
} Mercury_DirEnt;

#endif
