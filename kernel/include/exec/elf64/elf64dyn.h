#ifndef __MERCURY__EXEC__ELF64__ELF64DYN_H
#define __MERCURY__EXEC__ELF64__ELF64DYN_H

#include <exec/elf64/elf64loader.h>
#include <exec/elf64/elf64.h>

int elf64_handle_ptdynamic(Elf64_Phdr* phdr, Elf64_Load_Info* load_info);
int elf64_relocate(Elf64_Rela* rel, Elf64_Load_Info* load_info);
int elf64_relocate_sym(Elf64_Rela* rel, Elf64_Load_Info* load_info);

#endif
