#ifndef __MERCURY__FS__VFS__VFS_H
#define __MERCURY__FS__VFS__VFS_H

#include <types.h>
#include <blkdev.h>

struct VFSNodeOps;
struct VFSMount;

typedef struct
{
	uint64_t ino;
	int dirent_size;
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
	int (*read)(VFSNode* node, void* buffer, size_t offset, size_t length);
	int (*write)(VFSNode* node, void* buffer, size_t offset, size_t length);
	int (*close)(VFSNode* node);
	uint32_t (*get_size)(VFSNode* node);
	int (*read_dir)(VFSNode* node, DirEnt* buffer, size_t count);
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

void vfs_init();
VFSNode* vfs_resolve(char* path);
int vfs_mount(VFSNode* node, char* path);
int vfs_mount_root(VFSNode* node);

uint32_t vfs_open(char* path);
int vfs_read(uint32_t fd_id, void* buffer, size_t length);
int vfs_write(uint32_t fd_id, void* buffer, size_t length);
int vfs_close(uint32_t fd_id);
int vfs_seek(uint32_t fd_id, uint32_t offset);
uint32_t vfs_get_size(uint32_t fd_id);

#endif
