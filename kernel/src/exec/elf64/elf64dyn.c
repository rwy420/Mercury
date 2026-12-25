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
			case DT_RELA:
				load_info->relocations = (Elf64_Rela*) (load_info->image + dyn[i].d_un.d_ptr);
				break;
			case DT_RELASZ:
				load_info->rel_size = dyn[i].d_un.d_val;
				break;
			case DT_RELAENT:
				uint64_t rel_entry_size = dyn[i].d_un.d_val;
				dbgprintf("RELSIZE: %x\n", rel_entry_size);
				if(rel_entry_size != sizeof(Elf64_Rela)) return -ENOEXEC;
				break;
			case DT_PLT_REL:
				if(dyn[i].d_un.d_val != DT_RELA)
				{
					dbgprintf("UNHANDLED RELOCATION TYPE\n");
					return -1;
				}

				break;
			case DT_JMPREL:
				load_info->jmp_relocations = (Elf64_Rela*) (load_info->image +  dyn[i].d_un.d_ptr);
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

int elf64_relocate(Elf64_Rela* rel, Elf64_Load_Info* load_info)
{
	if(load_info->relocations)
	{
		uint32_t relocation_count = load_info->rel_size / sizeof(Elf64_Rela);

		for(uint32_t i = 0; i < relocation_count; i++)
		{
			elf64_relocate_sym(&load_info->relocations[i], load_info);
		}
	}

	if(load_info->jmp_relocations)
	{
		uint32_t relocation_count = load_info->jmprel_size / sizeof(Elf64_Rela);

		for(uint32_t i = 0; i < relocation_count; i++)
		{
			elf64_relocate_sym(&load_info->jmp_relocations[i], load_info);
		}
	}



	return 0;
}

int elf64_relocate_sym(Elf64_Rela* rel, Elf64_Load_Info* load_info)
{
	uint64_t type = ELF64_R_TYPE(rel->r_info);
	uint64_t sym = ELF64_R_SYM(rel->r_info);
	uint64_t target = load_info->offset + rel->r_offset;
	uint64_t* target_vaddr = (uint64_t*) PHYS_TO_VIRT(virtual_to_physical(load_info->mm->pml4t, load_info->offset + rel->r_offset));

	switch(type)
	{
		case R_X86_64_JMP_SLOT:
			char* symlit = elf64_dynsym_get_lit(sym, load_info);
			void* addr = elf64_total_lookup(symlit, load_info);
			*target_vaddr = (uint64_t) addr;
		
			break;

		default:
			dbgprintf("UNHANDLED RELOCATION %u FOR 0x%x\n", type, target);
			break;
	}

	return 0;
}
