#include <fd.h>
#include <fs/vfs/vfs.h>
#include <memory/common.h>
#include <memory/heap.h>
#include <vesa.h>

FileDescriptor g_file_descriptors[MAX_FD_COUNT];

FileDescriptor* create_fd()
{
	for(int i = 0; i < MAX_FD_COUNT; i++)
	{
		if(g_file_descriptors[i].attributes == 0x00)
		{
			g_file_descriptors[i].attributes = 0x01;
			g_file_descriptors[i].id = i;
			VFSNode* node = (VFSNode*) kmalloc(sizeof(VFSNode));
			g_file_descriptors[i].node = node;
			memset(node, 0, sizeof(VFSNode));
			return &g_file_descriptors[i];
		}
	}

	return 0;
}

void close_fd(int fd)
{
	memset(&g_file_descriptors[fd], 0, sizeof(FileDescriptor));
	g_file_descriptors[fd].attributes = 0x00;
}
