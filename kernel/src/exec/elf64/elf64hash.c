#include <exec/elf64/elf64hash.h>
#include <string.h>

uint32_t elf64_sysv_hash(const char* name)
{
	uint32_t h = 0;
	uint32_t g;

	while(*name)
	{
		h = (h << 4) + *name++;

		g = h & 0xF0000000;
		if(g) h ^= g >> 24;

		h &= ~g;
	}

	return h;
}

Elf64_Sym* elf64_hash_lookup(const char* name, Elf64_Load_Info* load_info)
{
	uint32_t hash = elf64_sysv_hash(name);
	Elf64_Sysv_Hash* dthash = (Elf64_Sysv_Hash*) (load_info->image + load_info->hash_off);
	uint32_t* buckets = dthash->table;
	uint32_t* chains = &dthash->table[dthash->nbucket];

	uint32_t bucket = hash % dthash->nbucket;	
	uint32_t index = buckets[bucket];

	while(index != 0)
	{
		Elf64_Sym* dynsym = &((Elf64_Sym*) (load_info->image + load_info->dynsym_off))[index];
		const char* symlit = (char*) (load_info->image + load_info->dynstr_off + dynsym->st_name);
	
		if(!strcmp(name, symlit))
		{
			return dynsym;
		}

		index = chains[index];
	}

	return 0;
}
