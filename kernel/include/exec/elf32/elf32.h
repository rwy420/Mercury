#ifndef __MERCURY__EXEC__ELF32__ELF32_H
#define __MERCURY__EXEC__ELF32__ELF32_H

#include <types.h>

#define ELF_IDENT 0x10

#define EI_MAG0 0x7F
#define EI_MAG1 'E'
#define EI_MAG2 'L'
#define EI_MAG3 'F'

#define ET_EXEC 0x2
#define ET_DYN 0x3

#define SHT_SYMTAB 0x2
#define SHT_STRTAB 0x3
#define SHT_REL 0x9
#define SHT_DYNSYM 0xB

#define PT_LOAD 0x1
#define PT_DYNAMIC 0x2

#define DT_NULL 0x0
#define DT_NEEDED 0x1
#define DT_PLT_REL_SIZE 0x2
#define DT_HASH 0x4
#define DT_STRTAB 0x5
#define DT_SYMTAB 0x6
#define DT_RELA 0x7
#define DT_REL 0x11
#define DT_RELSZ 0x12
#define DT_RELENT 0x13
#define DT_PLT_REL 0x14
#define DT_JMPREL 0x17

#define R_386_GLOB_DAT 0x6
#define R_386_JMP_SLOT 0x7
#define R_386_RELATIVE 0x8

#define ELF32_R_SYM(INFO)	((INFO) >> 8)
#define ELF32_R_TYPE(INFO)	((uint8_t)(INFO))

typedef uint16_t Elf32_Half;
typedef uint32_t Elf32_Off;
typedef uint32_t Elf32_Addr;
typedef uint32_t Elf32_Word;
typedef int32_t Elf32_Sword;

typedef struct
{
	uint8_t e_ident[ELF_IDENT];
	Elf32_Half e_type;
	Elf32_Half e_machine;
	Elf32_Word e_version;
	Elf32_Addr e_entry;
	Elf32_Off e_phoff;
	Elf32_Off e_shoff;
	Elf32_Word e_flags;
	Elf32_Half e_ehsize;
	Elf32_Half e_phentsize;
	Elf32_Half e_phnum;
	Elf32_Half e_shentsize;
	Elf32_Half e_shnum;
	Elf32_Half e_shstrndx;
} __attribute__((packed)) Elf32_Ehdr;

typedef struct
{
	Elf32_Word	sh_name;
	Elf32_Word	sh_type;
	Elf32_Word	sh_flags;
	Elf32_Addr	sh_addr;
	Elf32_Off	sh_offset;
	Elf32_Word	sh_size;
	Elf32_Word	sh_link;
	Elf32_Word	sh_info;
	Elf32_Word	sh_addralign;
	Elf32_Word	sh_entsize;
} __attribute__((packed)) Elf32_Shdr;

typedef struct
{
    uint32_t   p_type;
    Elf32_Off  p_offset;
    Elf32_Addr p_vaddr;
    Elf32_Addr p_paddr;
    uint32_t   p_filesz;
    uint32_t   p_memsz;
	uint32_t   p_flags;
	uint32_t   p_align;
} __attribute__((packed)) Elf32_Phdr;

typedef struct
{
	Elf32_Word		st_name;
	Elf32_Addr		st_value;
	Elf32_Word		st_size;
	uint8_t			st_info;
	uint8_t			st_other;
	Elf32_Half		st_shndx;
} __attribute__((packed)) Elf32_Sym;

typedef struct
{
	Elf32_Addr		r_offset;
	Elf32_Word		r_info;
} __attribute__((packed)) Elf32_Rel;

typedef struct
{
	Elf32_Sword d_tag;

	union
	{
		Elf32_Word d_val;
		Elf32_Addr d_ptr;
	} d_un;
} __attribute__((packed)) Elf32_Dyn;

int is_elf_image(Elf32_Ehdr* hdr);

#endif
