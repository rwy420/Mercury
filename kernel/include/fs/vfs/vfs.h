#ifndef __MERCURY__FS__VFS__VFS_H
#define __MERCURY__FS__VFS__VFS_H

#include <types.h>
#include <blkdev.h>
#include <stat.h>

struct VFSNodeOps;
struct VFSMount;

typedef enum
{
	SEEK_SET, 
	SEEK_CUR,
	SEEK_END
} SEEK_WHENCE;

typedef struct
{
	uint64_t ino;
	uint64_t off;
	uint16_t reclen;
	uint8_t type;
	char name[];
} DirEnt;

typedef struct
{
	uint64_t ino;
	uint16_t refcount;
	void* fs_object;
	struct VFSMount* mounted;
	struct FileSystem* fs;
	uint32_t type;
} VFSNode;

typedef struct VFSNodeOps
{
	VFSNode* (*lookup)(VFSNode* dir, const char* name);
	void (*free)(VFSNode* node);
	int (*open)(VFSNode* node);
	ssize_t (*read)(VFSNode* node, void* buffer, size_t offset, size_t length);
	ssize_t (*write)(VFSNode* node, void* buffer, size_t offset, size_t length);
	int (*close)(VFSNode* node);
	int (*stat)(VFSNode* node, Stat* stat_buffer);
	ssize_t (*get_size)(VFSNode* node);
	ssize_t (*readdir)(VFSNode* node, DirEnt* buffer, size_t* offset);
} VFSNodeOps;

typedef struct FileSystem
{
	char* name;
	BlkDev* dev;
	VFSNode* root;
	VFSNode* mount_point;
	VFSNodeOps* ops; //TODO: this actually is VFSNode business, so move it there maybe
	void* data;
} FileSystem;

typedef struct VFSMount
{
	FileSystem* fs;
} VFSMount;

typedef struct
{
	void* iov_base;
	size_t iov_len;
} IOVec;

void vfs_init();
VFSNode* vfs_resolve(char* path);
int vfs_mount(VFSNode* node, char* path);
int vfs_mount_root(VFSNode* node);

int open(char* path);
ssize_t read(int fd, void* buffer, size_t length);
ssize_t write(int fd, void* buffer, size_t length);
int close(int fd);
size_t seek(int fd, uint32_t offset, int whence);
ssize_t get_size(int fd);

#endif
