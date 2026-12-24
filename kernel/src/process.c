#include <process.h>
#include <multitasking.h>
#include <irqlock.h>
#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/heap.h>
#include <memory/kmap.h>
#include <memory/mm.h>
#include <string.h>
#include <memory/layout.h>
#include <printf.h>
#include <exec/elf64/elf64loader.h>
#include <fs/vfs/vfs.h>
#include <vm.h>
#include <errno.h>
#include <tss.h>

extern Task* g_task_list;
extern volatile Task* g_current_task;
extern TSS g_tss;

void syscall_exit(CPUState* cpu)
{
	irq_lock();
	kprintf("\nProcess exited with code %i\n", (uint32_t) 0/*cpu->*/);
	kill_task(g_current_task);

	Task* parent = g_current_task->parent;
	if(parent->state == TASK_WAITING && parent->wait_reason == WAIT_CHILD) parent->state = TASK_RUNNING;

	__asm__("int $0x81");
}

pid_t syscall_fork(CPUState* cpu)
{
	pid_t child = fork();
	return child;
}

int syscall_waitpid(CPUState* cpu)
{
	pid_t pid = cpu->rbx; //-1 = any child
	int* stat = (int*) cpu->rcx;
	int options = cpu->rdx;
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
				//TODO *stat setting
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

int syscall_execve(CPUState* cpu)
{
	const char* path = (char*) cpu->rbx;
	const char** argv = (const char**) cpu->rcx;
	const char** envp = (const char**) cpu->rdx;

	int err = execve(path, argv, 0);
	
	return err;
}

int syscall_wait4(CPUState* cpu)
{
	dbgprintf("UNHANDLED SYSCALL: wait4\nI'm just gonna wait4ever then...\n");
	kill_task(g_current_task);
	__asm__("int $0x81");
	return 0;
} 

static void setup_task_stack(Task* task, const char** argv, const char** envp)
{
	// TODO: envp passing
	if(!argv) return;

	void* stack = kmap((void*) virtual_to_physical(task->mm->pml4t, USER_STACK_VADDR + task->stack_size - PAGE_SIZE));
	stack += task->esp & 0xFFF;
	uint32_t* argc = stack;
	uint32_t* ptrs = (uint32_t*) (stack + sizeof(uint32_t*));
	char* data = (char*) (task->esp + MAX_ARGS * sizeof(uint32_t*));

	int i;
	for(i = 0; i < MAX_ARGS; i++)
	{
		const char* current = argv[i];
		if(!current) break;

		ptrs[i] = (uint32_t) data;
		int arg_len = strlen(current);
		memcpy((void*) ALIGN_DOWN(((uint32_t) stack), PAGE_SIZE) + (((uint32_t) data) & 0xFFF), current, arg_len);

		data += arg_len;
	}

	*argc = i;

	kunmap(stack);
}

//TODO: COW
pid_t fork()
{
	const Task* parent = g_current_task;
	const MM* parent_mm = parent->mm;
	const CPUState* parent_cpu = (CPUState*) parent->kernel_esp;
	Task* child = kmalloc(sizeof(Task));
	memset(child, 0, sizeof(Task));

	child->mm = mm_create(parent->mm->flags);
	
	void* kernel_stack = task_alloc_kstack(child);

	CPUState* cpu_state = (CPUState*) virtual_to_physical(parent->mm->pml4t, ((uint64_t) kernel_stack) + KSTACK_SIZE - sizeof(CPUState)); 

	child->kernel_stack_top = ((uint32_t) kernel_stack) + KSTACK_SIZE;
	child->kernel_esp = (uint32_t) cpu_state;

	cpu_state->cs = 0x1B;
	cpu_state->eflags = 0x202;
	cpu_state->ss = 0x23;

	child->stack_size = parent->stack_size;
	
	cpu_state->rsp = parent_cpu->rsp;

	cpu_state->rbp = parent_cpu->rbp;
	cpu_state->rip = parent_cpu->rip;

	cpu_state->rax = parent_cpu->rax;
	cpu_state->rbx = parent_cpu->rbx;
	cpu_state->rcx = parent_cpu->rcx;
	cpu_state->rdx = parent_cpu->rdx;
	cpu_state->rdi = parent_cpu->rdi;

	child->esp = cpu_state->rsp;
	cpu_state->rax = 0;

	/*for(int pdi = 1; pdi < PD_INDEX(KERNEL_VADDR); pdi++)
	{
		uint32_t entry = parent_mm->pd->entries[pdi];

		if(!(entry & PDE_PRESENT)) continue;

		uint32_t pt_phys = EXTRACT_FRAME(entry);

		const PageTable* pt = (const PageTable*) pt_phys;
		uint32_t v_base = pdi * 1024 * PAGE_SIZE;

		for(int pti = 0; pti < 1024; pti++)
		{
			entry = pt->entries[pti];

			if(!(entry & PTE_PRESENT)) continue;

			uint32_t virt = v_base + pti * PAGE_SIZE;
			uint32_t phys = entry & PTE_FRAME;

			void* page = mm_alloc_page(child->mm, (void*) virt, PTE_PRESENT | PTE_RW | PTE_USER);
			if(!page) // TODO make sure to free all other allocated memory
			{
				mm_destroy(child->mm);
				kfree(child);
				return -ENOMEM;
			}

			//FIXME ugly special case
			if(virt == USER_STACK_VADDR + child->stack_size - PAGE_SIZE) child->stack_top = (uint32_t) page;

			void* temp = kmap((void*) page);	
			memcpy(temp, (void*) virt, PAGE_SIZE);
			kunmap(temp);
		}
	}*/

	child->parent = parent;
	insert_task(child);
	child->state = TASK_RUNNING;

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

	dbgprintf("OK: %x\n", (uint64_t) entry);

	if(!g_current_task->stack_size) task.stack_size = 0x4000;

	void* stack = task_alloc_stack(&task, task.stack_size);
	if(!stack) return -ENOMEM;

	task.stack_top = (uint32_t) stack + task.stack_size;
	task.stack_size = task.stack_size;

	void* kernel_stack = task_alloc_kstack(&task);

	CPUState* cpu_state = (CPUState*) (((uint64_t) kernel_stack) + KSTACK_SIZE - sizeof(CPUState));
	task.kernel_stack_top = (uint64_t) kernel_stack + KSTACK_SIZE;
	task.kernel_esp = (uint64_t) cpu_state;

	uint64_t esp = ((uint32_t) USER_STACK_VADDR) + task.stack_size - 0x200; // Make space for argv and argc FIXME potentially
	cpu_state->rsp = esp;
	task.esp = esp;

	task.flags = 0;

//	setup_task_stack(&task, argv, 0);


	if(g_current_task->stack_size) free_task_stack(g_current_task);
	
	//__asm__ volatile("cli");
	mm_destroy(g_current_task->mm);
	memcpy(g_current_task, &task, sizeof(Task));
	g_tss.rsp[0] = task.kernel_stack_top;
	execve_leave((uint64_t) entry, task.esp,  VIRT_TO_PHYS((uint64_t) task.mm->pml4t), task.kernel_stack_top);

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

	void (*entry)() = elf64_load(buffer, file_size, mm, 0)->entry;
	if(!entry) return -ENOEXEC;
	Task* task = create_task(entry, 0, 0x1000, mm);

	//FIXME setup_task_stack(task, argc, argv, 0);

	kfree(buffer);
	close(file);

	task->state = TASK_RUNNING;

	return task->pid;
}
