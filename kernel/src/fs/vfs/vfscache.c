#include <fs/vfs/vfscache.h>
#include <memory/heap.h>
#include <vm.h>
#include <errno.h>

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
		if(entry->node->fs == fs && entry->node->ino == ino)
		{
			entry->node->refcount++;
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
		if(entry->node->ino == ino)
		{
			entry->node = node;
			return 0;
		}

		entry = entry->next;
	}

	entry = kmalloc(sizeof(VFSCacheEntry));
	if(!entry) return -ENOMEM;

	entry->node = node;
	entry->node->refcount = 1;
	entry->node->ino = ino;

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
		
		int idx = vfs_cache_hash(node->ino);
		VFSCacheEntry* entry = buckets[idx], *prev = 0;

		if(entry && entry->node->ino == node->ino)
		{
			buckets[idx] = entry->next;
			kfree(node);
			kfree(entry);
			return;
		}

		while(entry && entry->node->ino != node->ino)
		{
			prev = entry;
			entry = entry->next;
		}

		prev->next = entry->next;

		kfree(entry);
		kfree(node);
	}
}
