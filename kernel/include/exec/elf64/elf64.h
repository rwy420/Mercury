#ifndef __MERCURY__EXEC__ELF64__ELF64_H
#define __MERCURY__EXEC__ELF64__ELF64_H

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
#define DT_RELASZ 0x8
#define DT_RELAENT 0x9
#define DT_PLT_REL 0x14
#define DT_JMPREL 0x17

#define ELF64_R_SYM(info) 	((info) >> 32)
#define ELF64_R_TYPE(info) 	((info) & 0xffffffff)

#define R_X86_64_JMP_SLOT 0x7

typedef uint64_t Elf64_Addr;
typedef uint16_t Elf64_Half;
typedef uint64_t Elf64_Off;
typedef int32_t Elf64_Sword;
typedef int64_t Elf64_Sxword;
typedef uint32_t Elf64_Word;
typedef uint64_t ELf64_Lword;
typedef uint64_t Elf64_Xword;

typedef struct
{
	uint8_t 	e_ident[ELF_IDENT];
	Elf64_Half 	e_type;
	Elf64_Half 	e_machine;
	Elf64_Word 	e_version;
	Elf64_Addr 	e_entry;
	Elf64_Off 	e_phoff;
	Elf64_Off 	e_shoff;
	Elf64_Word 	e_flags;
	Elf64_Half 	e_ehsize;
	Elf64_Half 	e_phentsize;
	Elf64_Half 	e_phnum;
	Elf64_Half 	e_shentsize;
	Elf64_Half 	e_shnum;
	Elf64_Half 	e_shstrndx;
} __attribute__((packed)) Elf64_Ehdr;

typedef struct
{
	Elf64_Word	sh_name;
	Elf64_Word	sh_type;
	Elf64_Xword	sh_flags;
	Elf64_Addr	sh_addr;
	Elf64_Off	sh_offset;
	Elf64_Xword	sh_size;
	Elf64_Word	sh_link;
	Elf64_Word	sh_info;
	Elf64_Xword	sh_addralign;
	Elf64_Xword	sh_entsize;
} __attribute__((packed)) Elf64_Shdr;

typedef struct
{
	Elf64_Word 	p_type;
	Elf64_Word 	p_flags;
	Elf64_Off  	p_offset;
	Elf64_Addr 	p_vaddr;
	Elf64_Addr 	p_paddr;
	Elf64_Xword   	p_filesz;
	Elf64_Xword  	p_memsz;
	Elf64_Xword  	p_align;
} __attribute__((packed)) Elf64_Phdr;

typedef struct
{
	Elf64_Word	st_name;
	uint8_t		st_info;
	uint8_t		st_other;
	Elf64_Half	st_shndx;
	Elf64_Addr	st_value;
	Elf64_Xword	st_size;
} __attribute__((packed)) Elf64_Sym;

typedef struct
{
	Elf64_Addr		r_offset;
	Elf64_Xword		r_info;
	Elf64_Sxword 		r_append;
} __attribute__((packed)) Elf64_Rela;

typedef struct
{
	Elf64_Sxword d_tag;

	union
	{
		Elf64_Xword d_val;
		Elf64_Addr d_ptr;
	} d_un;
} __attribute__((packed)) Elf64_Dyn;

int is_elf_image(Elf64_Ehdr* hdr);

#endif
