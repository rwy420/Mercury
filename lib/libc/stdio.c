#include "./stdio.h"
#include "./syscall.h"

ssize_t read(int fd, const char* buffer, size_t length)
{
	return syscall(0x00, fd, (uint64_t) buffer, length, 0, 0);
}

ssize_t write(int fd, const char* buffer, size_t length)
{
	return syscall(0x01, fd, (uint64_t) buffer, length, 0, 0);
}

int open(const char* path, int flags)
{
	return syscall(0x02, (uint64_t) path, flags, 0, 0, 0);
}

int close(int fd)
{
	return syscall(0x03, fd, 0, 0, 0, 0);
}

uint32_t lseek(int fd, uint32_t offset, int whence)
{
	return syscall(0x08, fd, offset, whence, 0, 0);
} 
