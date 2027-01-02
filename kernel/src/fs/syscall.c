#include <fs/syscall.h>
#include <fd.h>
#include <errno.h>
#include <string.h>
#include <user.h>
#include <stat.h>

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

static ssize_t do_write(uint32_t fd, void* buffer, ssize_t length)
{
	char kbuffer[0xFF] = {0};
	size_t nwritten = 0;

	while(nwritten < length)
	{
		size_t bytes_rep = length - nwritten < sizeof(kbuffer) ? length - nwritten : sizeof(kbuffer);

		if(copy_from_user(&kbuffer, buffer + nwritten, bytes_rep)) return -EIO;
		ssize_t n = write(fd, &kbuffer, bytes_rep);

		if(n < 0) return n;

		nwritten += n;
		if(n < bytes_rep) break;
	}

	return nwritten;
}

ssize_t syscall_write(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	void* buffer = (void*) cpu->rsi;
	ssize_t length = cpu->rdx;
	
	return do_write(fd, buffer, length);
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

int syscall_stat(CPUState* cpu)
{
	char filename[0xFF];
	strncpy_from_user(&filename, (void*) cpu->rdi, sizeof(filename));
	Stat stat;
	memset(&stat, 0, sizeof(Stat));
	
	VFSNode* node = vfs_resolve(filename); 
	if(!node) return -ENOENT;

	if(!node->fs->ops->stat) return -ENOSYS;
	int err = node->fs->ops->stat(node, &stat);
	if(err) return err;

	if(copy_to_user((void*) cpu->rsi, &stat, sizeof(Stat))) return -EIO;
	return 0;
}

ssize_t syscall_writev(CPUState* cpu)
{
	uint64_t fd = cpu->rdi;
	size_t vlen = cpu->rdx;

	IOVec iovec[vlen];
	copy_from_user(&iovec, (void*) cpu->rsi, vlen * sizeof(IOVec));

	IOVec* current;
	ssize_t nwritten = 0;
	for(int i = 0; i < vlen; i++)
	{
		current = &iovec[i];
		ssize_t n = do_write(fd, current->iov_base, current->iov_len);
		if(n < 0) return n;

		nwritten += n;
	}

	return nwritten;
}

int syscall_fcntl(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	uint32_t cmd = cpu->rsi;
	uint64_t arg = cpu->rdx;

	/*dbgprintf("syscall_fcntl:\n");
	dbgprintf("   fd: %x\n", fd);
	dbgprintf("   cmd: %x\n", cmd);
	dbgprintf("   arg: %x\n", arg);*/

	return 0;
}

ssize_t syscall_getdents(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	ssize_t length = cpu->rdx;

	if(fd > MAX_FD_COUNT) return -EBADF;
	FileDescriptor* file = &g_file_descriptors[fd];
	if(!file) return -EBADF;

	ssize_t nread = 0;
	char buffer[0xFF] = {0};

	size_t offset = file->offset;
	while(nread < length)
	{
		ssize_t n = file->node->fs->ops->readdir(file->node, (void*) buffer, &offset);
		if(n < 0) return n;
		if(n == 0) break;

		if(nread + n > length) break;

		if(copy_to_user((DirEnt*) (cpu->rsi + nread), &buffer, n)) return -EIO;

		file->offset = offset;
		nread += n;
	}

	return nread;
}
