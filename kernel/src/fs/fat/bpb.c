#include <printf.h>
#include <fs/fat/bpb.h>
#include <fs/fat32/fat32.h>
#include <memory/heap.h>
#include <driver/ata/ata.h>
#include <string.h>
#include <errno.h>

int fat_read_bpb(BlkDev* dev, BPB* bpb_buffer, PartitionTableEntry* partition)
{
	char buffer[512];
	dev->ops->read_blocks(dev, partition->lba_start, buffer, 512);
	memcpy(bpb_buffer, buffer, 512);

	BPB* bpb = bpb_buffer;

	if(bpb->jmp_short[0] != 0xEB) return -EIO;

	kprintf("   <FAT> Has valid BPB\n");

	if(bpb->large_num_sectors != 0) return 1;
	
	return 0;
}
