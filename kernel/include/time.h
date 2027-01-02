#ifndef __MERCURY__TIME_H
#define __MERCURY__TIME_H

#include <types.h>

typedef uint64_t time_t;

typedef struct
{
	time_t tv_secs;
	time_t tv_nsecs;
} Timespec;

#endif
