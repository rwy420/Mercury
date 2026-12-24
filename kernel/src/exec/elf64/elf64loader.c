#include "memory/paging.h"
#include "vm.h"
#include <exec/elf64/elf64loader.h>
#include <exec/elf64/elf64.h>
#include <exec/elf64/elf64dyn.h>
#include <memory/heap.h>
#include <memory/layout.h>
#include <memory/frames.h>
#include <printf.h>
#include <string.h>
#include <errno.h>

extern PML4T* g_kernel_pmlt4;

void* elf64_get_entry(Elf64_Ehdr* hdr, Elf64_Load_Info* load_info)
{
	return (void*) hdr->e_entry + load_info->offset;
}

ssize_t elf64_load_segments(Elf64_Ehdr* hdr, Elf64_Phdr* phdr, Elf64_Load_Info* load_info)
{
	// Determine total size for allocation
	uint64_t min_vaddr = 0xFFFFFFFFFFFFFFFF, max_vaddr = 0;

	for(int i = 0; i < hdr->e_phnum; i++)
	{
		if(phdr[i].p_type != PT_LOAD) continue;
		if(phdr[i].p_vaddr < min_vaddr) min_vaddr = phdr[i].p_vaddr;
		else if((phdr[i].p_vaddr + phdr[i].p_memsz) > max_vaddr) max_vaddr = phdr[i].p_vaddr + phdr[i].p_memsz;
	}

	min_vaddr += load_info->offset;
	max_vaddr += load_info->offset;

	min_vaddr = ALIGN_DOWN(min_vaddr, FRAME_SIZE);
	max_vaddr = ALIGN_UP(max_vaddr, FRAME_SIZE);

	uint64_t total_size = max_vaddr - min_vaddr;

	uint32_t num_frames = ALIGN_UP(total_size, PAGE_SIZE) / PAGE_SIZE;

	void* pages = mm_alloc_pages(load_info->mm, (void*) min_vaddr, num_frames, P_PRESENT | P_RW | P_USER);
	if(!pages) return -ENOMEM;

	for (int i = 0; i < hdr->e_phnum; ++i)
	{
		if (!phdr[i].p_filesz)
		{
			continue;
		}

		void* psegment = (void*) load_info->image + phdr[i].p_offset;

		/*kprintf("OFF: %x\n\n", phdr[i].p_offset);
		char* test = (char*) psegment;
		for(int i = 0; i < 0x20; i++)
		{
			kprintf("%x ", (char) test[i]);
		}
		kprintf("\n");*/

		void* vsegment = (void*) PHYS_TO_VIRT((uint64_t) pages) + phdr[i].p_offset;

		//dbgprintf("VSEG: %x OFFSET: %x SIZE: %x\n", (uint64_t) vsegment, phdr[i].p_offset, phdr[i].p_filesz);

		switch(phdr[i].p_type)
		{
			case PT_LOAD:				
				memcpy(vsegment, psegment, phdr[i].p_filesz);
				//dbgprintf("COPIED TO %x\n", (uint64_t) vsegment);
				//if(phdr[i].p_offset == 0x1000) for(;;);
				break;
			case PT_DYNAMIC:
				int err = elf64_handle_ptdynamic(&phdr[i], load_info);
				if(err) return err;
				break;
			default:
				break;
		}
	}

	return total_size;
}

Elf64_Load_Info* elf64_load(void* elf_start, uint32_t size, MM* mm, Elf64_Load_Info* parent)
{
	Elf64_Load_Info* load_info = kmalloc(sizeof(Elf64_Load_Info));
	if(!load_info) return 0;
	memset(load_info, 0, sizeof(Elf64_Load_Info));

	if(parent)
	{
		mm = parent->mm;
		load_info->parent = parent;
	}
	else load_info->next_obj = EXEC_OBJ_VADDR; 

	Elf64_Ehdr* hdr = (Elf64_Ehdr*) elf_start;
    	Elf64_Phdr* phdr = (Elf64_Phdr*)(elf_start + hdr->e_phoff);
	Elf64_Shdr* shdr = (Elf64_Shdr*)(elf_start + hdr->e_shoff);

	if (!is_elf_image(hdr))
	{
        	kprintf("<ELF> Invalid ELF image\n");
      		return 0;
    	}

	load_info->image = elf_start;
	load_info->mm = mm;

   	switch(hdr->e_type)
	{
		case(ET_EXEC):
			load_info->offset = 0;

			// We shouldn't load ET_EXEC as children
			if(parent)
			{
				kprintf("Tried loading ET_EXEC as ELF32 child\n");
				return 0;
			}
			break;
		case (ET_DYN):
			if(parent) load_info->offset = parent->next_obj;
			else load_info->offset = DYN_EXEC_VADDR;
		
			break;
	}

	uint64_t segments_size = elf64_load_segments(hdr, phdr, load_info);
	if(!segments_size) return 0;

	if(parent) parent->next_obj += segments_size;

	// Only do relocations after every child of the parent executable has been loaded
	if(!parent)
	{
		for(int i = 0; i < load_info->needed_count; i++)
		{
			Elf64_Load_Info* lib = load_info->needed[i];
			elf64_relocate(lib->relocations, lib);
		}
	
		elf64_relocate(load_info->relocations, load_info);
	}

	load_info->entry = elf64_get_entry(hdr, load_info);

	return load_info;
}
