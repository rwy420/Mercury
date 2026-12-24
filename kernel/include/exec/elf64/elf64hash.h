#ifndef __MERCURY__EXEC__ELF64__ELF64HASH_H
#define __MERCURY__EXEC__ELF64__ELF64HASH_H

#include <exec/elf64/elf64.h>
#include <exec/elf64/elf64loader.h>
#include <types.h>

typedef struct
{
	uint32_t nbucket;
	uint32_t nchain;
	uint32_t table[];
} Elf64_Sysv_Hash;

uint32_t elf64_sysv_hash(const char* name);
Elf64_Sym* elf64_hash_lookup(const char* name, Elf64_Load_Info* load_info);

#endif
