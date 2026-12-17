#ifndef __MERCURY__FD_H
#define __MERCURY__FD_H

#define MAX_FD_COUNT 0xFF

#include <hardware/interrupts.h>
#include <types.h>
#include <fs/vfs/vfs.h>

typedef enum
{
	FD_FAT32_FILE,
	FD_DEVICE
} FILE_DESCRIPTOR_TYPE;

typedef enum
{
	SEEK_SET,
	SEEK_CUR,
	SEEK_END
} SEEK_WHENCE;

typedef struct
{
	uint32_t id;
	uint8_t attributes;
	FILE_DESCRIPTOR_TYPE type;
	uint32_t offset;
	VFSNode* node;
} FileDescriptor;

void fd_init();
FileDescriptor* create_fd();
void close_fd(int fd);

int syscall_read(CPUState* cpu);
int syscall_write(CPUState* cpu);
int syscall_open(CPUState* cpu);
int syscall_close(CPUState* cpu);
int syscall_lseek(CPUState* cpu);

int syscall_getdents(CPUState* cpu);

#endif
