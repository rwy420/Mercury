#include <memory/syscall.h>
#include <memory/paging.h>
#include <memory/mm.h>
#include <errno.h>
#include <user.h>
#include <string.h>
#include <multitasking.h>

extern volatile Task* g_current_task;

void* syscall_mmap(CPUState* cpu)
{
	uint64_t addr = cpu->rdi;
	size_t len = cpu->rsi;
	uint64_t prot = cpu->rdx;
	uint64_t flags = cpu->r10;
	int64_t fd = cpu->r8;
	uint64_t off = cpu->r9;

	if(!user_range_ok(addr, len)) return MAP_FAILED;

	if(fd >= 0) return MAP_FAILED;

	uint32_t page_flags = P_PRESENT | P_USER;
	if(page_flags & PROT_WRITE || page_flags & PROT_READ) page_flags |= P_RW;
	if(!(page_flags & PROT_EXEC)) /*page_flags |= P_NO_EXEC*/;

	if(flags & MAP_FIXED)
	{
		if(page_set_flags(g_current_task->mm->pml4t, addr, page_flags)) return MAP_FAILED;

		return (void*) addr;
	}
	else if(flags & MAP_ANONYMOUS)
	{
		ALIGN_UP(len, PAGE_SIZE);
		void* region = find_mmap_region(g_current_task->mm, len);
		if(!region) return MAP_FAILED;

		void* pages = mm_alloc_pages(g_current_task->mm, region, len / PAGE_SIZE, page_flags, 0);
		if(!pages) return MAP_FAILED;

		memset((void*) PHYS_TO_VIRT((uint64_t) pages), 0, len);

		return region;
	}

	return MAP_FAILED;
}

uint64_t syscall_brk(CPUState* cpu)
{
	uint64_t brk = cpu->rdi;

	if(!brk) return g_current_task->brk_end;

	int64_t inc = ALIGN_UP(brk - g_current_task->brk_end, PAGE_SIZE);
	
	if(inc > 0)
	{
		void* pages = mm_alloc_pages(g_current_task->mm, (void*) g_current_task->brk_end, inc / PAGE_SIZE,
				P_PRESENT | P_RW | P_USER, 0);
		if(!pages) return -ENOMEM;
	}
	else
	{
		mm_free_pages(g_current_task->mm, (void*) g_current_task->brk_end + inc, inc / PAGE_SIZE);
	}

	g_current_task->brk_end += inc;

	return g_current_task->brk_end;
}
