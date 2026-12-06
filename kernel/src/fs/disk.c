#include <fs/disk.h>
#include <fs/fat/bpb.h>
#include <fs/fat/fat.h>
#include <fs/fat32/fat32.h>
#include <driver/ata/ata.h>
#include <memory/heap.h>
#include <memory/common.h>
#include <printf.h>
#include <dev.h>

int disk_init_mbr(BlkDev* dev)
{
	uint8_t mbr_buffer[512];
	dev->ops->read_blocks(dev, 0, mbr_buffer, 512);

	MBR* mbr = (MBR*) mbr_buffer;

	if(mbr->signature != 0xAA55) return 0;

	Device* diskdev = kmalloc(sizeof(Device));
	gen_drive_name(diskdev->name);
	diskdev->data = dev;
	diskdev->attributes = 0x02;
	device_register(diskdev);

	for(uint8_t i = 0; i < 3; i++) 
	{
		PartitionTableEntry* entry = &mbr->partition_table_entries[i];
		if(entry->type == 0) break;

		kprintf("<MBR> Disk partition %u:\n   Type: 0x%x\n   Size: %u MB\n", (uint32_t) i, (uint32_t) entry->type, (uint32_t) (entry->num_sectors
					* 512) / 1024 / 1024);

		Device* partitiondev = kmalloc(sizeof(Device));
		memcpy(partitiondev->name, diskdev->name, 3);
		partitiondev->name[3] = '1' + i;
		partitiondev->name[4] = '\0';
		partitiondev->attributes = 0x02;

		BlkDev* partitionblkdev = kmalloc(sizeof(BlkDev));

		partitionblkdev->block_size = SECTOR_SIZE;
		partitionblkdev->block_count = -1; //TODO
		partitionblkdev->flags = 0;
		partitionblkdev->parent = dev;
		partitionblkdev->ops = dev->ops;
		partitionblkdev->start_lba = entry->lba_start;
		partitionblkdev->data = dev->data;

		partitiondev->data = partitionblkdev;

		partitiondev->data = partitionblkdev;
		device_register(partitiondev);

		if(entry->type == 0x0C)
		{
			BPB bpb_buffer;
			int fat_type = fat_read_bpb(dev, &bpb_buffer, entry);

			switch(fat_type)
			{
				case -1:
					kprintf("<FAT> Could not read the FAT BPB\n");
					break;
				case 0:
					break;
				case 1:
					uint8_t* ebpb_buffer = (uint8_t*) &bpb_buffer + sizeof(BPB);
					EBPB_FAT32* ebpb = (EBPB_FAT32*) ebpb_buffer;
					VFSMount* fat32 = fat32_mount(partitionblkdev, &bpb_buffer, ebpb);
					vfs_mount_root(fat32->fs->root);
					break;
			}
		}
	}

	return 1;
}
