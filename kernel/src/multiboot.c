#include <multiboot.h>
#include <printf.h>
#include <vm.h>
#include <panic.h>
#include <string.h>
#include <exec/elf64/elf64.h>
//#include <exec/elf32/elf32loader.h>

extern uint64_t kernel_start_address;
extern uint64_t kernel_end_address;

multiboot_info_t* mb;

//static Elf32_Shdr* kernel_symtab;
//static Elf32_Shdr* kernel_strtab;

void mb_confirm(uint32_t multiboot, uint32_t magic)
{
	mb = (multiboot_info_t*) multiboot;

	if(magic != MULTIBOOT_BOOTLOADER_MAGIC) panic("Multiboot header is invalid", 0);
}

void mb_get_vesa(VesaInfo* vesa_info)
{
	vesa_info->fb = mb->framebuffer_addr;
	vesa_info->fb_height = mb->framebuffer_height;
	vesa_info->fb_width = mb->framebuffer_width;
}

multiboot_module_t* mb_init_modules()
{
	kprintf("<GRUB> Loaded %u module(s)\n", mb->mods_count);

	return (multiboot_module_t*) mb->mods_addr;
}

uint8_t mb_module_count()
{
	return mb->mods_count;
}

multiboot_module_t* mb_get_module(uint8_t idx)
{
	if(idx >= mb->mods_count) return 0;

	multiboot_module_t* mods = (multiboot_module_t*) mb->mods_addr;
	return &mods[idx];
}

void mb_get_kernel_syms()
{
	/*if(!(mb->flags & (1 << 5))) dbgprintf("SYMS NOT SUPPORTED");

	Elf32_Shdr* shdrs = (Elf32_Shdr*)(mb->syms.elf.addr);

	Elf32_Shdr* shstrtab_shdr = &shdrs[mb->syms.elf.shndx];
	uint32_t shnum = mb->syms.elf.num;
	uint32_t shentsz = mb->syms.elf.size;

	char* shstrtab = (char*) shstrtab_shdr->sh_addr;

	for(uint32_t i = 0; i < shnum; i++)
	{
		Elf32_Shdr* shdr = &shdrs[i];
		char* name = shstrtab + shdr->sh_name;
		
		if(!strcmp(name, ".symtab"))
		{
			kernel_symtab = shdr;
		}
		else if(!strcmp(name, ".strtab"))
		{
			kernel_strtab = shdr;
		}
	}*/
}

char* mb_get_next_kernel_sym(uint32_t addr)
{
	/*if(!kernel_symtab || !kernel_strtab) return 0;

	Elf32_Sym* syms = (Elf32_Sym*) kernel_symtab->sh_addr;
	Elf32_Sym* closest = &syms[0];

	for(int i = 0; i < kernel_symtab->sh_size / sizeof(Elf32_Sym); i++)
	{
		if(addr - syms[i].st_value < addr - closest->st_value) closest = &syms[i];
	}

	return (char*) (kernel_strtab->sh_addr + closest->st_name);*/

	return "!";
}
