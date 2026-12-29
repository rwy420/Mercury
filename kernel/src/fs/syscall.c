#include <fs/syscall.h>
#include <fd.h>
#include <errno.h>
#include <user.h>

extern FileDescriptor g_file_descriptors[MAX_FD_COUNT];

ssize_t syscall_read(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	ssize_t length = cpu->rdx;

	char buffer[0xFF] = {0};
	size_t nread = 0;

	while(nread < length)
	{
		size_t bytes_rep = length - nread < sizeof(buffer) ? length - nread : sizeof(buffer);
			
		ssize_t n = read(fd, &buffer, bytes_rep);
		if(copy_to_user((void*) cpu->rsi + nread, (void*) buffer, n)) return -EIO;
		if(n < 0) return n;

		nread += n;
		if(n < bytes_rep) break;
	}

	void* buf = (void*) cpu->rsi;

	return nread;
}

ssize_t syscall_write(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	ssize_t length = cpu->rdx;

	char buffer[0xFF] = {0};
	size_t nwritten = 0;

	while(nwritten < length)
	{
		size_t bytes_rep = length - nwritten < sizeof(buffer) ? length - nwritten : sizeof(buffer);

		if(copy_from_user(&buffer, (void*) cpu->rsi + nwritten, bytes_rep)) return -EIO;
		ssize_t n = write(fd, &buffer, bytes_rep);

		if(n < 0) return n;

		nwritten += n;
		if(n < bytes_rep) break;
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
	//TODO: Use offsets on open directories and use those so read_dir can get a starting point. Can then read one DirEnt at a time and won't have to touch user data
	uint32_t fd_idx = cpu->rdi;
	DirEnt* buffer = (DirEnt*) cpu->rsi;
	size_t count = cpu->rdx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return -EBADF;
	if(!fd->node->fs->ops || !fd->node->fs->ops->read_dir) return -EIO;

	ssize_t read = fd->node->fs->ops->read_dir(fd->node, buffer, count);

	return read;
}
