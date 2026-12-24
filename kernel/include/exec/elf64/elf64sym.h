#ifndef __MERCURY__EXEC__ELF64__ELF64SYM_H
#define __MERCURY__EXEC__ELF64__ELF64SYM_H

#include <exec/elf64/elf64loader.h>

char* elf64_dynsym_get_lit(uint32_t idx, Elf64_Load_Info* load_info);

#endif
