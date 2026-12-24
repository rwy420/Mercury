#include <exec/elf64/elf64sym.h>
#include <vm.h>
#include <exec/elf64/elf64.h>
#include <exec/elf64/elf64dynlib.h>
#include <memory/paging.h>
#include <exec/elf64/elf64dyn.h>
#include <errno.h>

int elf64_handle_ptdynamic(Elf64_Phdr* phdr, Elf64_Load_Info* load_info)
{
	Elf64_Dyn* dyn = (Elf64_Dyn*) (load_info->image + phdr->p_offset);
	uint32_t count = phdr->p_memsz / sizeof(Elf64_Dyn);
	char* needed_paths[16];

	for(int i = 0; i < count; i++)
	{
		switch(dyn[i].d_tag)
		{
			case DT_NULL:
				// Doesn't seem to always end at the entry at count, therefore we'll exit after a DT_NULL entry
				goto pt_dynamic_end;
				break;
			case DT_NEEDED:
				needed_paths[load_info->needed_count++] = (char*) dyn[i].d_un.d_ptr;
				break;
			case DT_PLT_REL_SIZE:
				load_info->jmprel_size = dyn[i].d_un.d_val;
				break;
			case DT_HASH:
				load_info->hash_off = dyn[i].d_un.d_ptr;
				break;
			case DT_STRTAB:
				load_info->dynstr_off = dyn[i].d_un.d_ptr;
				break;
			case DT_SYMTAB:
				load_info->dynsym_off = dyn[i].d_un.d_ptr;
				break;
			case DT_REL:
				load_info->relocations = (Elf64_Rel*) (load_info->image + dyn[i].d_un.d_ptr);
				break;
			case DT_RELSZ:
				load_info->rel_size = dyn[i].d_un.d_val;
				break;
			case DT_RELENT:
				uint64_t rel_entry_size = dyn[i].d_un.d_val;
				if(rel_entry_size != sizeof(Elf64_Rel)) return -ENOEXEC;
				break;
			case DT_PLT_REL:
				int plt_rel_type = dyn[i].d_un.d_val;
				if(plt_rel_type == DT_RELA) dbgprintf("UNSUPPORTED PLT_REL_TYPE = DT_RELA\n");
				break;
			case DT_JMPREL:
				load_info->jmp_relocations = (Elf64_Rel*) (load_info->image +  dyn[i].d_un.d_ptr);
				break;
		}
	}

pt_dynamic_end:
	
	for(int i = 0; i < load_info->needed_count; i++)
	{
		Elf64_Load_Info* info = elf64_handle_dtneeded(needed_paths[i], load_info);

		if(!info) return -ENOEXEC;
		load_info->needed[i] = info;
	}
	
	return 0;
}

int elf64_relocate(Elf64_Rel* rel, Elf64_Load_Info* load_info)
{
	if(load_info->relocations)
	{
		uint32_t relocation_count = load_info->rel_size / sizeof(Elf64_Rel);

		for(uint32_t i = 0; i < relocation_count; i++)
		{
			elf64_relocate_sym(&load_info->relocations[i], load_info);
		}
	}

	if(load_info->jmp_relocations)
	{
		uint32_t relocation_count = load_info->jmprel_size / sizeof(Elf64_Rel);

		for(uint32_t i = 0; i < relocation_count; i++)
		{
			elf64_relocate_sym(&load_info->jmp_relocations[i], load_info);
		}
	}

	return 0;
}

int elf64_relocate_sym(Elf64_Rel* rel, Elf64_Load_Info* load_info)
{
	uint32_t type = ELF64_R_TYPE(rel->r_info);
	uint32_t sym = ELF64_R_SYM(rel->r_info);
	
	uint32_t target_vaddr = load_info->offset + rel->r_offset;
	uint32_t* target;
	copy_from_mm(load_info->mm, target, target_vaddr, sizeof(uint32_t*));

	switch(type)
	{
		/*case R_386_RELATIVE:
			if(sym != 0) return -ENOEXEC;
				
			*target = target_vaddr + load_info->offset;

			break;
	
		case R_386_JMP_SLOT:
		case R_386_GLOB_DAT:
			char* symlit = elf32_dynsym_get_lit(sym, load_info);
			void* addr = elf32_total_lookup(symlit, load_info);

			*target = (uint32_t) addr;

			break;*/

		default:
			dbgprintf("Unhandled relocation %u\n", type);
			break;
	}

	//copy_to_mm(load_info->mm, target, (void*) target_vaddr, sizeof(uint32_t*));

	return 0;
}
