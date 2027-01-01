#include <fs/vfs/vfs.h>
#include <fs/vfs/vfscache.h>
#include <fs/devfs/devfs.h>
#include <fd.h>
#include <printf.h>
#include <vm.h>
#include <vesa.h>
#include <memory/heap.h>
#include <errno.h>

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

int open(char* path)
{
	VFSNode* node = vfs_resolve(path);

	if(!node) return -ENOENT;

	FileDescriptor* fd = create_fd();
	fd->node = node;

	return fd->id;
}

ssize_t read(int fd, void* buffer, size_t length)
{
	if(fd > MAX_FD_COUNT) return -EBADF;
	FileDescriptor* file = &g_file_descriptors[fd];
	if(!file) return -EBADF;

	ssize_t nread = 0;
	if(file->node->fs->ops->read) nread = file->node->fs->ops->read(file->node, buffer, file->offset, length);
	else return -EIO;

	file->offset += nread;

	return nread;
}

ssize_t write(int fd, void* buffer, size_t length)
{
	if(fd > MAX_FD_COUNT) return -EBADF;
	FileDescriptor* file = &g_file_descriptors[fd];
	if(!file) return -EBADF;

	ssize_t nwritten = 0;
	if(file->node->fs->ops->write) nwritten = file->node->fs->ops->write(file->node, buffer, file->offset, length);
	else return -EROFS;

	file->offset += nwritten;

	return nwritten;
}

int close(int fd)
{
	if(fd > MAX_FD_COUNT) return -EBADF;
	FileDescriptor* file = &g_file_descriptors[fd];
	if(!file) return -EBADF;

	vfs_cache_put(file->node);
	if(file->node->fs->ops->close) return file->node->fs->ops->close(file->node);
	else return -EIO;
}

size_t seek(int fd, uint32_t offset, int whence)
{
	if(fd > MAX_FD_COUNT) return -EBADF;
	FileDescriptor* file = &g_file_descriptors[fd];
	if(!file) return -EBADF;

	switch(whence)
	{
		case SEEK_SET:
			file->offset = offset;
			break;

		case SEEK_CUR:
			file->offset += offset;
			break;

		case SEEK_END:
			ssize_t size = get_size(fd);
			if(size < 0) return size;

			file->offset = size;
			break;

		default:
			return -EIO;
		
	}

	return file->offset;
}

ssize_t get_size(int fd)
{
	if(fd > MAX_FD_COUNT) return -EBADF;
	FileDescriptor* file = &g_file_descriptors[fd];
	if(!file) return -EBADF;

	if(file->node->fs->ops->get_size) return file->node->fs->ops->get_size(file->node);
	else return -EIO;
}
