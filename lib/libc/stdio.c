#include "./stdio.h"
#include "./syscall.h"

ssize_t read(int fd, const char* buffer, size_t length)
{
	return syscall(0x03, fd, (uint64_t) buffer, length);
}

ssize_t write(int fd, const char* buffer, size_t length)
{
	return syscall(0x04, fd, (uint64_t) buffer, length);
}

int open(const char* path, int flags)
{
	return syscall(0x05, (uint64_t) path, flags, 0);
}

int close(int fd)
{
	return syscall(0x06, fd, 0, 0);
}

uint32_t lseek(int fd, uint32_t offset, int whence)
{
	return syscall(0x13, fd, offset, whence);
} 
