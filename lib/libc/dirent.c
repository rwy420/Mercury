#include "./dirent.h"
#include "./syscall.h"

ssize_t getdents(int fd, void* buffer, size_t count)
{
	return syscall(0x8D, fd, (uint64_t) buffer, count);
}
