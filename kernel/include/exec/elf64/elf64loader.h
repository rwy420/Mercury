#ifndef __MERCURY__EXEC__ELF64__ELF64LOADER_H
#define __MERCURY__EXEC__ELF64__ELF64LOADER_H

#include <memory/paging.h>
#include <memory/mm.h>
#include <types.h>
#include <exec/elf64/elf64.h>

typedef struct Elf64_Load_Info
{
	void* image;
	void* entry;
	uint64_t offset;
	uint64_t vend; // End of program aka brk_start
	uint64_t next_obj; // Only for parent executables to help place the dynlibs
	MM* mm;

	uint64_t dynstr_off;
	uint64_t dynsym_off;
	uint64_t hash_off;
	Elf64_Rela* relocations,* jmp_relocations;
	uint32_t rel_size, jmprel_size;


	struct Elf64_Load_Info* parent;
	struct Elf64_Load_Info* needed[16];
	uint32_t needed_count;
} Elf64_Load_Info;

void elf64_get_sections(Elf64_Ehdr* ehdr, Elf64_Shdr* shdr, Elf64_Load_Info* load_info);
void* elf64_get_entry(Elf64_Ehdr* hdr, Elf64_Load_Info* load_info);
ssize_t elf64_load_segments(Elf64_Ehdr* hdr, Elf64_Phdr* phdr, Elf64_Load_Info* load_info);

Elf64_Load_Info* elf64_load(void* elf_start, uint32_t size, MM* mm, Elf64_Load_Info* parent);

#endif
