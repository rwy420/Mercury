#ifndef __MERCURY__FS__FAT32__FAT32_DIR_H
#define __MERCURY__FS__FAT32__FAT32_DIR_H

#include <fs/fat/fat.h>
#include <fs/vfs/vfs.h>

VFSNode* fat32_lookup(VFSNode* dir, const char* name);
ssize_t fat32_readdir(VFSNode* node, DirEnt* buffer, size_t* offset);

#endif
