#include <fs/syscall.h>
#include <fd.h>
#include <errno.h>

extern FileDescriptor g_file_descriptors[MAX_FD_COUNT];

ssize_t syscall_read(CPUState* cpu)
{
	uint32_t fd = cpu->ebx;
	char* buffer = (char*) cpu->ecx;
	ssize_t length = cpu->edx;

	ssize_t bytes = read(fd, buffer, length);

	return bytes;
}

ssize_t syscall_write(CPUState* cpu)
{
	uint32_t fd = cpu->ebx;
	char* buffer = (char*) cpu->ecx;
	ssize_t length = cpu->edx;

	ssize_t bytes = write(fd, buffer, length);

	return bytes;
}

int syscall_open(CPUState* cpu)
{
	char* filename = (char*) cpu->ebx;
	int flags = cpu->ecx;

	int fd = open(filename);

	return fd; 
}

int syscall_close(CPUState* cpu)
{
	uint32_t fd = cpu->ebx;
	return -ENOSYS;
}

int syscall_lseek(CPUState* cpu)
{
	return -ENOSYS;
}

ssize_t syscall_getdents(CPUState* cpu)
{
	uint32_t fd_idx = cpu->ebx;
	DirEnt* buffer = (DirEnt*) cpu->ecx;
	size_t count = cpu->edx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return -EBADF;
	if(!fd->node->fs->ops || !fd->node->fs->ops->read_dir) return -EIO;

	ssize_t read = fd->node->fs->ops->read_dir(fd->node, buffer, count);

	return read;
}
