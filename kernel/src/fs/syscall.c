#include "vm.h"
#include <fs/syscall.h>
#include <fd.h>
#include <errno.h>
#include <user.h>

extern FileDescriptor g_file_descriptors[MAX_FD_COUNT];

ssize_t syscall_read(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	char* buffer = (char*) cpu->rsi;
	ssize_t length = cpu->rdx;

	ssize_t bytes = read(fd, buffer, length);

	return bytes;
}

ssize_t syscall_write(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	ssize_t length = cpu->rdx;

	char buffer[0xFF];
	size_t nwritten = 0;

	while(nwritten < length)
	{
		size_t bytes_rep = length - nwritten < sizeof(buffer) ? length - nwritten : sizeof(buffer);

		if(copy_from_user(&buffer, (void*) cpu->rsi + nwritten, bytes_rep)) return -EIO;

		ssize_t n = write(fd, &buffer, length);

		if(n < 0) return n;

		nwritten += n;
	}

	return nwritten;
}

int syscall_open(CPUState* cpu)
{
	char filename[0xFF];
	strncpy_from_user(&filename, (void*) cpu->rdi, sizeof(filename));
	int flags = cpu->rsi;
	int fd = open(filename);

	return fd; 
}

int syscall_close(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	return -ENOSYS;
}

int syscall_lseek(CPUState* cpu)
{
	return -ENOSYS;
}

ssize_t syscall_getdents(CPUState* cpu)
{
	uint32_t fd_idx = cpu->rdi;
	DirEnt* buffer = (DirEnt*) cpu->rsi;
	size_t count = cpu->rdx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return -EBADF;
	if(!fd->node->fs->ops || !fd->node->fs->ops->read_dir) return -EIO;

	ssize_t read = fd->node->fs->ops->read_dir(fd->node, buffer, count);

	return read;
}
