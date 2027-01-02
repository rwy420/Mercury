#include <fs/fat32/fat32.h>
#include <memory/heap.h>
#include <fs/fat/fat.h>
#include <driver/ata/ata.h>
#include <fs/fat32/fat32_dir.h>
#include <string.h>
#include <fs/vfs/vfs.h>
#include <fs/vfs/vfscache.h>
#include <errno.h>
#include <types.h>

#include <vm.h>

VFSNodeOps g_fat32_ops = 
{
	.lookup = fat32_lookup,
	.free = fat32_free,
	.open = fat32_open,
	.read = fat32_read,
	.write = fat32_write,
	.close = fat32_close,
	.stat = fat32_stat,
	.get_size = fat32_get_size,
	.readdir = fat32_readdir
};

VFSMount* fat32_mount(BlkDev* dev, BPB* bpb, EBPB_FAT32* ebpb)
{
	FAT32Volume* volume = kmalloc(sizeof(FAT32Volume));
	if(!volume) return 0;

	memcpy(&volume->bpb, bpb, sizeof(BPB));
	memcpy(&volume->ebpb, ebpb, sizeof(EBPB_FAT32));
	volume->fat_start = bpb->num_reserved_sectors;
	volume->data_start = volume->fat_start + (bpb->num_fats * ebpb->num_sectors_per_fat);
	volume->root_cluster = ebpb->root_dir_cluster;
	volume->sectors_per_cluster = bpb->num_sectors_per_cluster;


	VFSNode* result_node = kmalloc(sizeof(VFSNode));
	FileSystem* fs = kmalloc(sizeof(FileSystem));
	fs->data = volume;
	fs->dev = dev;
	fs->mount_point = 0;
	fs->name = 0;
	fs->ops = &g_fat32_ops;
	fs->root = result_node;

	VFSMount* result = kmalloc(sizeof(VFSMount));
	result->fs = fs;

	FAT32Node* entry_node = kmalloc(sizeof(FAT32Node));
	FATDirectoryEntry* entry = kmalloc(sizeof(FATDirectoryEntry));
	memset(entry, 0, sizeof(FATDirectoryEntry));
	entry->first_cluster_lo = volume->root_cluster;

	entry_node->entry = entry;
	entry_node->blkdev = dev;

	result_node->refcount = 0;
	result_node->fs_object = entry_node;
	result_node->mounted = 0;
	result_node->fs = fs;
	result_node->type = 0;

	return result;
}

uint32_t fat_get_next_cluster(BlkDev* dev, uint32_t fat_start, uint32_t cluster)
{
	uint32_t fat_offset = cluster * 4;
	uint32_t fat_sector = fat_start + (fat_offset / dev->block_size);
	uint32_t entry_offset = fat_offset % dev->block_size;
    
	uint8_t sector_buffer[512];
	dev->ops->read_blocks(dev, fat_sector, sector_buffer, dev->block_size);

	uint32_t next = *(uint32_t*)(sector_buffer + entry_offset) & 0x0FFFFFFF;
	return next;
}

void fat32_free(VFSNode* node)
{
	FAT32Node* fat32node = node->fs_object;
	kfree(fat32node->entry);
}

int fat32_open(VFSNode* node)
{
	return 0;
}

ssize_t fat32_read(VFSNode* node, void* buffer, size_t offset, size_t length)
{
	FAT32Node* fat32node = node->fs_object;
	FATDirectoryEntry* dir_entry = fat32node->entry;
	FAT32Volume* volume = node->fs->data;
	BlkDev* dev = fat32node->blkdev;

	uint32_t dir_entry_nsectors = ALIGN_UP(dir_entry->size, dev->block_size) / dev->block_size;
	uint32_t current_cluster = fat_dir_entry_to_cluster(dir_entry);
	uint32_t sectors_current_cluster = 0;

	uint32_t sector_offset_start = offset % dev->block_size;
	uint32_t sector_offset = offset / dev->block_size;

	uint32_t file_off = 0;
	size_t bytes_read = 0;

	uint8_t sector_buffer[dev->block_size];

	while(!(length == 0 || file_off > dir_entry->size))
	{
		if(!sector_offset)
		{
			uint32_t bytes_rep = 512 - sector_offset_start;

			if(bytes_rep > length) bytes_rep = length;
			if(bytes_rep > dir_entry->size - file_off) bytes_rep = dir_entry->size - file_off;

			uint32_t sector = cluster_to_lba(current_cluster, node->fs) + sectors_current_cluster;		
			fat32node->blkdev->ops->read_blocks(fat32node->blkdev, sector, sector_buffer, dev->block_size);
			memcpy(buffer + bytes_read, sector_buffer + sector_offset_start, bytes_rep);
	
			sector_offset_start = 0;
			bytes_read += bytes_rep;
			length -= bytes_rep;
		}
		else sector_offset--;

		if(sectors_current_cluster >= volume->sectors_per_cluster)
		{
			current_cluster = fat_get_next_cluster(fat32node->blkdev, volume->fat_start, current_cluster);
			sectors_current_cluster = 0;
		}

		file_off += 512;
		sectors_current_cluster++;
	}

	return bytes_read;
}

ssize_t fat32_write(VFSNode* node, void* buffer, size_t offset, size_t length)
{
	return -EROFS;
}

int fat32_close(VFSNode* node)
{
	return 0;
}

int fat32_stat(VFSNode *node, Stat *stat_buffer)
{
	FAT32Node* fat32node = node->fs_object;


	stat_buffer->dev = 0;
	stat_buffer->ino = node->ino;
	stat_buffer->nlink = 0;

	stat_buffer->mode = 0x4000 | 0755; // bruh
	stat_buffer->uid = 0;
	stat_buffer->gid = 0;
	stat_buffer->rdev = 0;
	stat_buffer->size = fat32node->entry->size;
	stat_buffer->blksize = fat32node->blkdev->block_size;
	stat_buffer->blocks = ALIGN_UP(stat_buffer->size / stat_buffer->blksize, stat_buffer->blksize);

	stat_buffer->atim.tv_nsecs = stat_buffer->atim.tv_secs = 0;
	stat_buffer->mtim.tv_nsecs = stat_buffer->mtim.tv_secs = 0;
	stat_buffer->ctim.tv_nsecs = stat_buffer->mtim.tv_secs = 0;

	return 0;
}

ssize_t fat32_get_size(VFSNode* node)
{
	FAT32Node* fat32node = node->fs_object;
	FATDirectoryEntry* dir_entry = fat32node->entry;
	return dir_entry->size;
}
