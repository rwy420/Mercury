#include <fs/fat/fat.h>
#include <fs/fat32/fat32.h>
#include <fs/fat32/fat32_dir.h>
#include <fs/vfs/vfs.h>
#include <fs/vfs/vfscache.h>
#include <string.h>
#include <memory/heap.h>
#include <driver/ata/ata.h>
#include <vesa.h>
#include <errno.h>

extern VFSNodeOps g_fat32_ops;

static uint64_t fat32_get_ino(FATDirectoryEntry* entry)
{
	return entry->first_cluster_lo; //TODO: This is bad
}

VFSNode* fat32_lookup(VFSNode* dir, const char* n/*name*/)
{
	FAT32Node* fat32node = dir->fs_object;
	FATDirectoryEntry* dir_entry = fat32node->entry;
	FAT32Volume* volume = dir->fs->data;

	VFSNode* result = 0;
	FATDirectoryEntry* result_entry = kmalloc(sizeof(FATDirectoryEntry));
	uint8_t* cluster_buffer = kmalloc(volume->sectors_per_cluster * 512);

	// FAT32 is not case sensitive, therefore we will simply only use uppercase letters
	char name[strlen(n) + 1];
	memcpy(name, n, strlen(n) + 1);
	to_uppercase(name, strlen(n));

	fat32node->blkdev->ops->read_blocks(fat32node->blkdev, cluster_to_lba(fat_dir_entry_to_cluster(dir_entry), 
			dir->fs), cluster_buffer,
			volume->sectors_per_cluster * 512);

	
	for(int i = 0; i < (volume->sectors_per_cluster * 512) / sizeof(FATDirectoryEntry); i++)
	{
		FATDirectoryEntry* entry = (FATDirectoryEntry*) (cluster_buffer + i * sizeof(FATDirectoryEntry));
		if(entry->name[0] == 0x00) break;
		if(entry->name[0] == 0xE5) break;
		if(entry->attributes == 0x0F) continue; //TODO: LFN

		char current_entry_83[12];
		current_entry_83[11] = '\0';
				
		string_to_83_name(current_entry_83, name);

		if(!memcmp(current_entry_83, entry->name, 11))
		{
			memcpy(result_entry, entry, sizeof(FATDirectoryEntry));
		
			uint64_t result_ino = fat32_get_ino(result_entry);
			result = vfs_cache_find(dir->fs, result_ino);

			if(!result) 
			{
				result = kmalloc(sizeof(VFSNode));
				FAT32Node* fat32node_res = kmalloc(sizeof(FAT32Node));
				fat32node_res->blkdev = fat32node->blkdev;
				fat32node_res->entry = result_entry;

				result->fs_object = fat32node_res;
				result->mounted = 0;
				result->fs = dir->fs;
				result->type = 0;

				vfs_cache_insert(result, result_ino);
			}

			kfree(cluster_buffer);
			return result;
		}
	}

	kfree(cluster_buffer);
	return 0;
}

ssize_t fat32_readdir(VFSNode* node, DirEnt* buffer, size_t* offset)
{
	return -ENOSYS;
}
