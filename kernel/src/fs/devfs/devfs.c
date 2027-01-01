#include <dev.h>
#include <chardev.h>
#include <memory/heap.h>
#include <fs/devfs/devfs.h>
#include <fs/vfs/vfs.h>
#include <fs/vfs/vfscache.h>
#include <string.h>
#include <vm.h>

static char sdevfs[] = "DevFS";
static VFSNode devfs_root;
static FileSystem devfs_instance;

static VFSNode* devfs_lookup(VFSNode* dir, const char* name);
static ssize_t devfs_read(VFSNode* node, void* buffer, size_t offset, size_t length);
static ssize_t devfs_write(VFSNode* node, void* buffer, size_t offset, size_t length);
static int devfs_open(VFSNode* node);
static ssize_t devfs_readdir(VFSNode* node, DirEnt* buffer, size_t* offset);

extern Device* g_devices[];
extern int g_device_num; 

VFSNodeOps devfs_ops =
{
	.lookup = devfs_lookup,
	.open = devfs_open,
	.read = devfs_read,
	.write = devfs_write,
	.readdir = devfs_readdir 
};

void devfs_mount()
{
	devfs_instance.name = sdevfs;
	devfs_instance.dev = 0;
	devfs_instance.root = &devfs_root;
	devfs_instance.mount_point = 0;
	devfs_instance.ops = &devfs_ops;
	devfs_instance.data = 0;

	devfs_root.fs = &devfs_instance;


	vfs_mount(&devfs_root, "/dev/");
}

VFSNode* devfs_lookup(VFSNode* dir, const char* name)
{
	VFSNode* result = 0;

	for(int i = 0; i < g_device_num; i++)
	{
		Device* dev = g_devices[i];

		if(!strcmp(name, dev->name))
		{
			uint64_t ino = i;
			result = vfs_cache_find(dir->fs, ino);

			if(!result)
			{
				result = kmalloc(sizeof(VFSNode));
		
				result->fs_object = dev;
				result->mounted = 0;
				result->fs = dir->fs;
				result->type = 0;

				vfs_cache_insert(result, ino);
			}

			break;
		}
	}

	return result;
}

int devfs_open(VFSNode* node)
{
	return 0;
}

ssize_t devfs_read(VFSNode* node, void* buffer, size_t offset, size_t length)
{
	Device* dev = node->fs_object;
	ssize_t result = 0;

	if(dev->attributes == 0x02)
	{
		dbgprintf("UNHANDLED devfs_read");
	}
	else if(dev->attributes == 0x01)
	{
		CharDev* chardev = dev->data;
		result = chardev->ops->read(0, buffer, length);
	}

	return result;
}

ssize_t devfs_write(VFSNode* node, void* buffer, size_t offset, size_t length)
{
	Device* dev = node->fs_object;
	ssize_t nwritten = 0;

	//TODO: fix attributes; right now, 0x02 = blkdev, 0x01 = chardev
	if(dev->attributes == 0x02)
	{
		dbgprintf("UNHANDLED devfs_write\n");
	}
	else if(dev->attributes == 0x01)
	{
		CharDev* chardev = dev->data;
		nwritten = chardev->ops->write(0, buffer, length);
	}

	return nwritten;
}

ssize_t devfs_readdir(VFSNode* node, DirEnt* buffer, size_t* offset)
{
	if(!g_devices[*offset]) return 0;

	Device* dev = g_devices[*offset];
	size_t dirent_size = ALIGN_UP(sizeof(uint64_t) + sizeof(uint32_t) + strlen(dev->name) + 1, 0x10);

	buffer->dirent_size = dirent_size;
	buffer->ino = *offset;
	memcpy(buffer->name, dev->name, strlen(dev->name) + 1);

	*offset = *offset + 1;

	return dirent_size;
}
