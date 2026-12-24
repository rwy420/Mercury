#include <exec/elf64/elf64.h>

int is_elf_image(Elf64_Ehdr *hdr)
{
	if(hdr->e_ident[0] == EI_MAG0 && hdr->e_ident[1] == EI_MAG1 && hdr->e_ident[2] == EI_MAG2 &&
			hdr->e_ident[3] == EI_MAG3) return 1;

	return 0;
}
