#include <fs/vfs/vfscache.h>
#include <memory/heap.h>
#include <vm.h>

VFSCacheEntry* buckets[NODE_CACHE_SIZE];

static int vfs_cache_hash(uint64_t ino)
{
	ino ^= ino >> 30;
	ino *= 0xbf58476d1ce4e5b9ull;

	ino ^= ino >> 27;
	ino *= 0x94d049bb133111ebull;

	ino ^= ino >> 31;

	return ino % NODE_CACHE_SIZE;
}

VFSNode* vfs_cache_find(FileSystem* fs, uint64_t ino)
{
	int idx = vfs_cache_hash(ino);
	VFSCacheEntry* entry = buckets[idx];

	while(entry != 0)
	{
		if(entry->node->fs == fs && entry->ino == ino)
		{
			entry->node->refcount++;
			dbgprintf("GOT NODE %u FROM CACHE\n", ino);
			return entry->node;
		}

		entry = entry->next;
	}

	return 0;
}

int vfs_cache_insert(VFSNode* node, uint64_t ino)
{
	int idx = vfs_cache_hash(ino);
	VFSCacheEntry* entry = buckets[idx];

	while(entry != 0)
	{
		if(entry->ino == ino)
		{
			entry->node = node;
			return 0;
		}

		entry = entry->next;
	}

	entry = kmalloc(sizeof(VFSCacheEntry));
	if(!entry) return -1;

	entry->ino = ino;
	entry->node = node;
	entry->node->refcount = 1;

	entry->next = buckets[idx];
	buckets[idx] = entry;
	
	return 0;
}

VFSNode* vfs_cache_get(VFSNode* node)
{
	node->refcount++;
	return node;
}

void vfs_cache_put(VFSNode* node)
{
	node->refcount--;

	if(node->refcount == 0)
	{
		if(node->fs->ops->free) node->fs->ops->free(node);
		kfree(node);
	}
}
