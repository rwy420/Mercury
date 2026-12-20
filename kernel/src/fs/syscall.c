#include <fs/syscall.h>
#include <fd.h>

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

	return -1;
}

int syscall_lseek(CPUState* cpu)
{
	uint32_t fd_idx = cpu->ebx;
	FileDescriptor* fd = &g_file_descriptors[fd_idx];
	uint32_t offset = cpu->ecx;
	uint32_t whence = cpu->edx;
	uint32_t seek = 0;

	switch(whence)
	{
		case SEEK_SET:
			seek = offset;
			break;
		case SEEK_CUR:
			seek = fd->offset + offset;
			break;
		case SEEK_END: //TODO
			break;
		default:
			break;
	}

	fd->offset = seek;
	return 0; //TODO
}

ssize_t syscall_getdents(CPUState* cpu)
{
	uint32_t fd_idx = cpu->ebx;
	DirEnt* buffer = (DirEnt*) cpu->ecx;
	size_t count = cpu->edx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return -1;
	if(!fd->node->fs->ops || !fd->node->fs->ops->read_dir) return -1;

	ssize_t read = fd->node->fs->ops->read_dir(fd->node, buffer, count);

	return read;
}
