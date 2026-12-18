#include <fs/vfs/vfs.h>
#include <fs/vfs/vfscache.h>
#include <fs/devfs/devfs.h>
#include <fd.h>
#include <printf.h>
#include <vm.h>
#include <vesa.h>
#include <memory/heap.h>

extern FileDescriptor g_file_descriptors[];
VFSNode* root_vfs_node = 0;

void vfs_init()
{
	kprintf("<VFS> VFS Initialized\n");
	kprintf("<VFS> Mounting devfs at /dev\n");
	devfs_mount();
}

VFSNode* vfs_resolve(char* path)
{
	if(!root_vfs_node) goto not_found;

	VFSNode* current = root_vfs_node, *tmp = 0;
	vfs_cache_get(root_vfs_node);

	char* start = path;

	if(*start == '/') start++;

	if(*start == '\0') return root_vfs_node;

	while(*start)
	{
		char* end = start;

		while(*end && *end != '/')
		{
			end++;
		}

		int final = *end != '/' || (*end == '/' && *(end + 1) == '\0');

		char saved = *end;
		*end = '\0';

		if(current->fs->ops->lookup) tmp = current->fs->ops->lookup(current, start);
		else goto not_found;

		if(!tmp) goto not_found;
		if(final)
		{
			if(tmp->mounted)
			{
				return tmp->mounted->fs->root;
			}

			return tmp;
		}

		vfs_cache_put(current);
		current = tmp;
		
		if(current->mounted)
		{
			current = current->mounted->fs->root;
		}

		*end = saved;

		start = end;

		while(*start == '/') start++;
	}

not_found:
	dbgprintf("<VFS> Could not find '%s'\n", start);
	return 0;
}

int vfs_mount_root(VFSNode* node)
{
	root_vfs_node = node;
	return 0;
}

int vfs_mount(VFSNode* node, char* path)
{
	VFSNode* mount_point = vfs_resolve(path);
	VFSMount* mount = kmalloc(sizeof(VFSMount));
	mount->fs = node->fs;
	mount_point->mounted = mount;

	return 0;
}

uint32_t vfs_open(char* path)
{
	VFSNode* node = vfs_resolve(path);

	if(!node) return 0;

	FileDescriptor* fd = create_fd();
	fd->node = node;

	return fd->id;
}

int vfs_read(uint32_t fd_id, void* buffer, size_t length)
{
	if(fd_id > MAX_FD_COUNT) return -1;
	FileDescriptor* fd = &g_file_descriptors[fd_id];
	if(!fd) return -1;

	if(fd->node->fs->ops->read) return fd->node->fs->ops->read(fd->node, buffer, fd->offset, length);
	else return -1;
}

int vfs_write(uint32_t fd_id, void* buffer, size_t length)
{

}

int vfs_close(uint32_t fd_id)
{
	if(fd_id > MAX_FD_COUNT) return -1;
	FileDescriptor* fd = &g_file_descriptors[fd_id];
	if(!fd) return -1;

	vfs_cache_put(fd->node);
	if(fd->node->fs->ops->close) return fd->node->fs->ops->close(fd->node);
	else return -1;
}

int vfs_seek(uint32_t fd_id, uint32_t offset)
{

}

uint32_t vfs_get_size(uint32_t fd_id)
{
	FileDescriptor* fd = &g_file_descriptors[fd_id];
	return fd->node->fs->ops->get_size(fd->node);
}
