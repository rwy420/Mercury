#include <exec/elf64/elf64sym.h>

char* elf64_dynsym_get_lit(uint32_t idx, Elf64_Load_Info* load_info)
{
	Elf64_Sym* dynsym = (Elf64_Sym*) (load_info->image + load_info->dynsym_off);
	uint32_t dynstr_entry_off = dynsym[idx].st_name;

	return (char*) (load_info->image + load_info->dynstr_off + dynstr_entry_off);
}
