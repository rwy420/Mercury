#ifndef __MERCURY__FS__VFS__VFSCACHE_H
#define __MERCURY__FS__VFS__VFSCACHE_H

#define NODE_CACHE_SIZE 0x100

#include <fs/vfs/vfs.h>

typedef struct VFSCacheEntry
{
	uint64_t ino;
	VFSNode* node;
	struct VFSCacheEntry* next;
} VFSCacheEntry;

VFSNode* vfs_cache_find(FileSystem* fs, uint64_t ino);
int vfs_cache_insert(VFSNode* node, uint64_t ino);
VFSNode* vfs_cache_get(VFSNode* node);
void vfs_cache_put(VFSNode* node);

#endif
