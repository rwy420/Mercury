#include "vm.h"
#include <fd.h>
#include <fs/vfs/vfs.h>
#include <memory/common.h>
#include <memory/heap.h>
#include <vesa.h>

FileDescriptor g_file_descriptors[MAX_FD_COUNT];

void fd_init()
{
	memset(g_file_descriptors, 0, sizeof(g_file_descriptors));
}

FileDescriptor* create_fd()
{
	for(int i = 0; i < MAX_FD_COUNT; i++)
	{
		if(g_file_descriptors[i].attributes == 0x00)
		{
			g_file_descriptors[i].attributes = 0x01;
			g_file_descriptors[i].id = i;
			VFSNode* node = (VFSNode*) kmalloc(sizeof(VFSNode));
			g_file_descriptors[i].node = node;
			memset(node, 0, sizeof(VFSNode));
			return &g_file_descriptors[i];
		}
	}

	return 0;
}

void close_fd(int fd)
{
	memset(&g_file_descriptors[fd], 0, sizeof(FileDescriptor));
	g_file_descriptors[fd].attributes = 0x00;
}

int syscall_read(CPUState* cpu)
{
	uint32_t fd_idx = cpu->ebx;
	if(fd_idx > MAX_FD_COUNT) return 0;

	char* buffer = (char*) cpu->ecx;
	size_t length = cpu->edx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return 0; //TODO: ERRORS
	if(!fd->node->fs->ops || !fd->node->fs->ops->read) return 0;

	size_t read = fd->node->fs->ops->read(fd->node, buffer, fd->offset, length);

	return read;
}

int syscall_write(CPUState* cpu)
{
	uint32_t fd_idx = cpu->ebx;
	if(fd_idx > MAX_FD_COUNT) return 0;

	char* buffer = (char*) cpu->ecx;
	size_t length = cpu->edx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return 0; //TODO: ERRORS
	if(!fd->node->fs->ops || !fd->node->fs->ops->write) return 0;

	fd->node->fs->ops->write(fd->node, buffer, fd->offset, length);

	return length; //TODO
}

int syscall_open(CPUState* cpu)
{
	char* filename = (char*) cpu->ebx;
	int flags = cpu->ecx;

	dbgprintf("open: %s\n", filename);

	return vfs_open(filename);
}

int syscall_close(CPUState* cpu)
{
	//TODO
	uint32_t fd = cpu->ebx;

	return 0;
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

int syscall_getdents(CPUState* cpu)
{
	uint32_t fd_idx = cpu->ebx;
	DirEnt* buffer = (DirEnt*) cpu->ecx;
	size_t count = cpu->edx;

	FileDescriptor* fd = &g_file_descriptors[fd_idx];

	if(!fd) return -1;
	if(!fd->node->fs->ops || !fd->node->fs->ops->read_dir) return -1;

	size_t read = fd->node->fs->ops->read_dir(fd->node, buffer, count);

	return read;
}
