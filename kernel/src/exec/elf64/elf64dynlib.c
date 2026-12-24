#include "memory/paging.h"
#include <vm.h>
#include <exec/elf64/elf64hash.h>
#include <exec/elf64/elf64dynlib.h>
#include <printf.h>
#include <string.h>
#include <fs/vfs/vfs.h>
#include <memory/heap.h>

Elf64_Load_Info* elf64_handle_dtneeded(const char* nameoff, Elf64_Load_Info* load_info)
{
	const char* name = (char*) (load_info->image + load_info->dynstr_off + (uint64_t) nameoff);
	size_t name_len = strlen(name);
	char path[5 + name_len]; // /lib/ + strlen(name);
	memcpy(path, "/lib/", 5);
	memcpy(&path[5], name, name_len + 1/* Should include '\0'*/); 

	int lib_file = open(path);

	if(lib_file < 0) return 0;

	ssize_t lib_size = get_size(lib_file);
	uint8_t* lib_buffer = kmalloc(lib_size);

	if(!lib_buffer) goto error;

	ssize_t nread = read(lib_file, lib_buffer, lib_size);
	if(nread < lib_size) return 0;

	Elf64_Load_Info* lib = elf64_load(lib_buffer, lib_size, 0 /* Will use parent's pd if null*/, load_info);
	if(!lib) goto error;

	kfree(lib_buffer);
	close(lib_file);

	return lib;

error:
	close(lib_file);
	return 0;
}

void* elf64_total_lookup(const char* name, Elf64_Load_Info* load_info)
{
	if(load_info->parent) load_info = load_info->parent; // Always use the parent executable because it contains the array off all the libs
	
	for(int i = 0; i < load_info->needed_count; i++)
	{
		Elf64_Load_Info* lib = load_info->needed[i];
		return elf64_lib_lookup(name, lib);
	}
	
	return 0;
}

void* elf64_lib_lookup(const char* name, Elf64_Load_Info* load_info)
{
	Elf64_Sym* sym = elf64_hash_lookup(name, load_info);
	if(!sym) return 0;

	return (void*) (load_info->offset + sym->st_value);
}
