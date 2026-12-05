#ifndef __MERCURY__CHARDEV_H
#define __MERCURY__CHARDEV_H

#include <types.h>

typedef struct CharDev
{
	uint32_t flags;
	struct CharDevOps* ops;
	void* data;
} CharDev;

typedef struct CharDevOps
{
	int (*read)(uint32_t dev, void* buffer, size_t size);
	int (*write)(uint32_t dev, void* buffer, size_t size);
} CharDevOps;

#endif
