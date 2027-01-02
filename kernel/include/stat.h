#ifndef __MERCURY__STAT_H
#define __MERCURY__STAT_H

#include <types.h>
#include <time.h>

typedef struct
{
	uint32_t dev;
	uint64_t ino;
	uint64_t nlink;

	uint32_t mode;
	uint32_t uid;
	uint32_t gid;
	uint32_t pad;
	uint32_t rdev;
	size_t size;
	int blksize;
	int blocks;

	Timespec atim;
	Timespec mtim;
	Timespec ctim;

	long unused[3];
} Stat;

#endif
