#ifndef __MERCURY__FS__FAT32__FAT32_H
#define __MERCURY__FS__FAT32__FAT32_H

#include <blkdev.h>
#include <fs/fat/fat.h>
#include <fs/disk.h>
#include <fs/fat/bpb.h>
#include <fd.h>
#include <fs/vfs/vfs.h>

typedef struct
{
	BPB bpb;
	EBPB_FAT32 ebpb;
	uint32_t fat_start;
	uint32_t data_start;
	uint32_t root_cluster;
	uint32_t sectors_per_cluster;
} FAT32Volume;

typedef struct
{
	FATDirectoryEntry* entry;
	BlkDev* blkdev;
} FAT32Node;

VFSMount* fat32_mount(BlkDev* dev, BPB* bpb, EBPB_FAT32* ebpb);
uint32_t fat_get_next_cluster(BlkDev* dev, uint32_t fat_start, uint32_t cluster);

void fat32_free(VFSNode* node);
int fat32_open(VFSNode* node);
ssize_t fat32_read(VFSNode* node, void* buffer, size_t offset, size_t length);
ssize_t fat32_write(VFSNode* node, void* buffer, size_t offset, size_t length);
int fat32_close(VFSNode* node);
int fat32_stat(VFSNode* node, Stat* stat_buffer);
ssize_t fat32_get_size(VFSNode* node);

#endif
