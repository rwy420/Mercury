#ifndef __DIRENT_H
#define __DIRENT_H

#include "./types.h"

ssize_t getdents(int fd, void* buffer, size_t count);

#endif
