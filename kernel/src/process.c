#include <process.h>
#include <multitasking.h>
#include <irqlock.h>
#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/heap.h>
#include <memory/mm.h>
#include <string.h>
#include <memory/layout.h>
#include <printf.h>
#include <exec/elf64/elf64loader.h>
#include <fs/vfs/vfs.h>
#include <vm.h>
#include <errno.h>
#include <tss.h>
#include <user.h>
#include <sse.h>

extern Task* g_task_list;
extern volatile Task* g_current_task;
extern uint64_t kernel_rsp_top;
extern TSS g_tss;

static void do_exit(int status)
{
	irq_lock();
	g_current_task->exit_status = status;
	kill_task(g_current_task);

	__asm__("int $0x81");
}

void syscall_exit(CPUState* cpu)
{
	do_exit(cpu->rdi);
}

pid_t syscall_fork(CPUState* cpu)
{
	pid_t child = fork();
	return child;
}

pid_t syscall_vfork(CPUState* cpu)
{
	pid_t child = vfork();
	return child;
}

int syscall_waitid(CPUState* cpu)
{
	return -ENOSYS;
}

int syscall_execve(CPUState* cpu)
{
	char path[0xFF];
	strncpy_from_user(&path, (void*) cpu->rdi, sizeof(path));

	void* args_buffer = (void*) PHYS_TO_VIRT((uint64_t) mm_alloc_page(g_current_task->mm, 0, P_PRESENT | P_RW, 0));
	ExecArgs* args = (ExecArgs*) args_buffer;

	const char** user_argv = (const char**) cpu->rsi;
	const char** user_envp = (const char**) cpu->rdx;

	if(user_argv)
	{
		size_t written = 0;
		for(int i = 0;; i++)
		{
			const char* str;
			if(copy_from_user((void*) &str, (void*) &user_argv[i], sizeof(str))) return -EIO;

			if(!str)
			{
				args->argv[i] = 0;
				break;
			}

			if(i == MAX_ARGS) break;

			int left = strncpy_from_user(args->strings + written, (void*) str, MAX_ARGS_STRLEN - written);

			args->argv[i] = (args->strings) + written;
			written += (MAX_ARGS_STRLEN - written) - left;
		}
	}

	args->envp[0] = 0;
	args->envp[1] = 0; // No auxv

	const char** argv = (const char**) args->argv;
	const char** envp = (const char**) args->envp;

	int err = execve(path, argv, envp);
	
	return err;
}

int syscall_wait4(CPUState* cpu)
{
	pid_t pid = cpu->rdi;
	int* stat_ptr = (int*) cpu->rsi;
	int options = cpu->rdx;
	void* rusage = 0; //(void*) cpu->r10;
	int has_child = 0;

	for(;;)
	{
		uint32_t lock = irq_lock();

		Task* current = g_task_list;
		while(current)
		{
			if(current->parent != g_current_task) goto step;
			if(pid > 0 && current->pid != pid) goto step;

			has_child = 1;
		
			if(current->state == TASK_ZOMBIE)
			{
				pid_t c_pid = current->pid;

				uint8_t exit_status = current->exit_status & 0xFF;
				if(stat_ptr) copy_to_user(stat_ptr, &current->exit_status, sizeof(uint8_t));
			
				task_reap(current);
				irq_unlock(lock);
				return c_pid;
			}

step:
			current =  current->next;
		}

		if(!has_child)
		{
			irq_unlock(lock);
			return -ECHILD;
		}

		// TODO: options: WNOHANG...

		g_current_task->state = TASK_WAITING;
		g_current_task->wait_reason = WAIT_CHILD;
		__asm__("int $0x81");
	}
} 

int syscall_pause(CPUState* cpu)
{
	dbgprintf("syscall_pause: rip=%x\n", cpu->rip);
	g_current_task->state = TASK_WAITING;
	__asm__("int $0x81");

	return -ENOSYS;
}

int syscall_arch_prctl(CPUState* cpu)
{
	uint64_t option = cpu->rdi;
	uint64_t arg2 = cpu->rsi;

	switch(option)
	{
		case ARCH_SET_FS:
			g_current_task->fs_base = arg2;
			__asm__ volatile("wrmsr" : : "c" (0xC0000100), "a" ((uint32_t) g_current_task->fs_base), "d" ((uint32_t)(g_current_task->fs_base >> 32)) : "memory");
			break;

		default:
			return -ENOSYS;
	}

	return 0;
}

int syscall_set_tid_address(CPUState* cpu)
{
	uint64_t tidptr = cpu->rdi;

	return g_current_task->pid;
}

void syscall_exit_group(CPUState* cpu)
{
	do_exit(cpu->rdi);
}

// This totally sucks lol (//FIXME pls)
static void setup_task_stack(Task* task, const char** argv, const char** envp)
{
	if(!argv) return;

	task->rsp -= 0x200;
	((CPUState*) task->kernel_esp)->rsp -= 0x200;

	void* stack = (void*) PHYS_TO_VIRT(task->stack_top - PAGE_SIZE);
	stack += task->rsp & 0xFFF;
	uint32_t* argc = stack;
	uint64_t* ptrs = (uint64_t*) (stack + 8);
	char* data = (char*) (task->rsp + MAX_ARGS * sizeof(uint64_t*));

	int i;
	for(i = 0; i < MAX_ARGS; i++)
	{
		const char* current = argv[i];
		if(!current) break;

		ptrs[i] = (uint64_t) data;
		int arg_len = strlen(current) + 1;
		memcpy((void*) ALIGN_DOWN(((uint64_t) stack), PAGE_SIZE) + (((uint64_t) data) & 0xFFF), current, arg_len);

		data += arg_len;
	}

	ptrs[i] = 0;
	ptrs[i + 1] = 0;
	ptrs[i + 2] = 0;

	*argc = i;
}

static Task* fork_process(Task* parent)
{
	const MM* parent_mm = parent->mm;
	const CPUState* parent_cpu = (CPUState*) parent->kernel_esp;
	Task* child = kmalloc(sizeof(Task));
	memset(child, 0, sizeof(Task));

	child->mm = parent->mm;
	parent->mm->refcount++;

	void* kernel_stack = task_alloc_kstack(child);

	CPUState* cpu_state = (CPUState*) (((uint64_t) kernel_stack) + KSTACK_SIZE - sizeof(CPUState));
	child->kernel_stack_top = (uint64_t) kernel_stack + KSTACK_SIZE;
	child->kernel_esp = (uint64_t) cpu_state;

	cpu_state->cs = USER_CODE_SEGMENT;
	cpu_state->eflags = 0x202;
	cpu_state->ss = USER_DATA_SEGMENT;

	child->stack_size = parent->stack_size;
	
	cpu_state->rsp = parent_cpu->rsp;

	cpu_state->rbp = parent_cpu->rbp;
	cpu_state->rip = parent_cpu->rip;

	cpu_state->rax = parent_cpu->rax;
	cpu_state->rbx = parent_cpu->rbx;
	cpu_state->rcx = parent_cpu->rcx;
	cpu_state->rdx = parent_cpu->rdx;
	cpu_state->rdi = parent_cpu->rdi;

	child->fpu = alloc_fpu_state();

	child->rsp = cpu_state->rsp;
	cpu_state->rax = 0;

	child->brk_start = parent->brk_start;
	child->brk_end = child->brk_end;

	child->stack_top = parent->stack_top;

	child->parent = parent;
	insert_task(child);
	child->state = TASK_RUNNING;

	return child;
}

//TODO: COW
pid_t fork()
{
	Task* parent = g_current_task;
	Task* child = fork_process(parent);
	if(!child) return -ENOMEM;

	child->mm = mm_create(parent->mm->flags);
	MemoryRegion* current = parent->mm->regions;
	while(current)
	{
		if(current->flags & REGION_ALLOCATED_VPAGE)
		{
			void* pages = mm_alloc_pages(child->mm, current->start, current->size / PAGE_SIZE, P_PRESENT | P_RW | P_USER,
					current->flags);

			if(!pages) // TODO make sure to free all other allocated memory
			{
				mm_destroy(child->mm);
				kfree(child);
				return -ENOMEM;
			}

			//FIXME ugly special case
			if(current->flags & REGION_STACK) child->stack_top = ((uint64_t) pages) + child->stack_size;

			copy_from_user((void*) PHYS_TO_VIRT((uint64_t) pages), current->start, current->size);
		}

		current = current->next;
	}

	return child->pid;
}

pid_t vfork()
{
	Task* parent = g_current_task;
	Task* child = fork_process(parent);
	
	parent->state = TASK_WAITING;
	parent->wait_reason = WAIT_CHILD;
	__asm__("int $0x81");

	return child->pid;
}

int execve(const char* path, const char* argv[], const char* envp[])
{
	if(g_current_task == 0) return -ESRCH;
	Task task;
	memcpy(&task, g_current_task, sizeof(Task));

	int file = open(path);
	if(file < 0) return -file;

	task.mm = mm_create(0);
	if(!task.mm) return -ENOMEM;

	ssize_t file_size = get_size(file);
	if(file_size < 0) return -EIO;

	char* file_buffer = kmalloc(file_size);
	ssize_t nread = read(file, file_buffer, file_size);
	if(nread < file_size) return -EIO;

	Elf64_Load_Info* load_info = elf64_load(file_buffer, file_size, task.mm, 0);
	if(!load_info) return -ENOEXEC; //TODO: error handling, memory free'ing

	close(file);

	void (*entry)() = load_info->entry;
	task.brk_start = task.brk_end = load_info->vend;

	if(!g_current_task->stack_size) task.stack_size = 0x4000;

	void* stack = task_alloc_stack(&task, task.stack_size);
	if(!stack) return -ENOMEM;

	task.stack_top = (uint64_t) stack + task.stack_size;
	task.stack_size = task.stack_size;

	void* kernel_stack = task_alloc_kstack(&task);

	CPUState* cpu_state = (CPUState*) (((uint64_t) kernel_stack) + KSTACK_SIZE - sizeof(CPUState));
	task.kernel_stack_top = (uint64_t) kernel_stack + KSTACK_SIZE;
	task.kernel_esp = (uint64_t) cpu_state;

	task.fpu = alloc_fpu_state();

	uint64_t rsp = ((uint64_t) USER_STACK_VADDR) + task.stack_size - 8;
	cpu_state->rsp = rsp;
	task.rsp = rsp;

	task.flags = 0;

	setup_task_stack(&task, argv, 0);

	__asm__ volatile("cli");
	mm_destroy(g_current_task->mm); // This could potentially take very long and also is unsafe in general, should instead orphan this task and do the termination work later
	free_fpu_state(g_current_task->fpu);
	memcpy(g_current_task, &task, sizeof(Task));
	g_tss.rsp[0] = task.kernel_stack_top;
	kernel_rsp_top = task.kernel_stack_top;
	execve_leave((uint64_t) entry, task.rsp,  VIRT_TO_PHYS((uint64_t) task.mm->pml4t), task.kernel_stack_top);

	__asm__ volatile("ud2");
}

pid_t process_create(const char* path, int argc, char** argv)
{
	int file = open(path);
	if(file < 0) return -file;
	ssize_t file_size = get_size(file);
	if(file_size < 0) return -EIO;
	char* buffer = kmalloc(file_size);
	ssize_t nread = read(file, buffer, file_size);
	if(nread < file_size) return -EIO;

	MM* mm = mm_create(0);

	Elf64_Load_Info* load_info = elf64_load(buffer, file_size, mm, 0);
	if(!load_info) return -ENOEXEC;
	void (*entry)() = load_info->entry;
	if(!entry) return -ENOEXEC;

	Task* task = create_task(entry, 0, 0x1000, mm);

	task->brk_start = task->brk_end = load_info->vend; 

	//FIXME setup_task_stack(task, argc, argv, 0);

	kfree(buffer);
	close(file);

	task->state = TASK_RUNNING;

	return task->pid;
}
