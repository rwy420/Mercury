#ifndef __MERCURY__EXEC__ELF64__ELF64DYNLIB_H
#define __MERCURY__EXEC__ELF64__ELF64DYNLIB_H

#include <exec/elf64/elf64loader.h>

Elf64_Load_Info* elf64_handle_dtneeded(const char* nameoff, Elf64_Load_Info* load_info);
void* elf64_total_lookup(const char* name, Elf64_Load_Info* load_info);
void* elf64_lib_lookup(const char* name, Elf64_Load_Info* load_info);

#endif
