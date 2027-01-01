#include <thread.h>
#include <panic.h>
#include <memory/paging.h>
#include <memory/mm.h>
#include <types.h>
#include <memory/frames.h>
#include <multitasking.h>
#include <hardware/interrupts.h>
#include <string.h>
#include <memory/heap.h>
#include <memory/gdt.h>
#include <memory/layout.h>
#include <printf.h>
#include <vm.h>
#include <irqlock.h>
#include <tss.h>
#include <sse.h>

Task* g_task_list;
volatile Task* g_current_task;
uint64_t kernel_rsp_top;

pid_t next_pid;

extern TSS g_tss;

void idle_task()
{
	for(;;) __asm__ volatile("sti; hlt");
}

static Task* idle;

void tasks_init()
{
	next_pid = 0;

	idle = kthread_create("idle", idle_task);
	idle->state = TASK_WAITING;
}

void insert_task(Task* task)
{
	if(!task->pid) task->pid = next_pid++;
	task->next = 0;

	if(g_task_list == 0)
	{
		g_task_list = task;
	}
	else
	{
		Task* t = g_task_list;
		while(t->next) t = t->next;
		t->next = task;
	}
}

static int sched_remove(pid_t pid)
{
	Task* prev = 0, *current = g_task_list;

	// Can safely assume that pid 0 won't be removed
	while(current && current->pid != pid)
	{
		prev = current;
		current = current->next;
	}

	if(current)
	{
		prev->next = current->next;
		return 0;
	}

	return -1;
}

void task_reap(Task* task)
{
	if(sched_remove(task->pid) < 0)
	{
		dbgprintf("Tried to reap unknown task %u\n", task->pid);
		return;
	}

	if(task == g_current_task)
	{
		dbgprintf("Tried to reap active task\n");
		return;
	}

	mm_destroy(task->mm);
	free_fpu_state(task->fpu);
	kfree(task);
}

void kill_task(Task* task)
{
	task->state = TASK_ZOMBIE;
	
	Task* parent = task->parent;
	if(parent) if(parent->state == TASK_WAITING && parent->wait_reason == WAIT_CHILD) parent->state = TASK_RUNNING;
}

Task* create_task(void entry(), uint32_t flags, uint32_t stack_size, MM* mm)
{
	if(next_pid > MAX_TASKS) return 0;
	if(stack_size == 0) stack_size = PAGE_SIZE;

	Task* task = (Task*) kmalloc(sizeof(Task));
	if(!task) return 0;
	memset(task, 0, sizeof(Task));	

	task->flags = flags;
	task->mm = mm;

	void* kernel_stack = task_alloc_kstack(task);

	CPUState* cpu_state = (CPUState*) ((uint64_t) kernel_stack) + KSTACK_SIZE - sizeof(CPUState); 

	task->kernel_stack_top = ((uint64_t) kernel_stack) + KSTACK_SIZE;
	task->kernel_esp = (uint64_t) cpu_state;

	stack_size = ALIGN_UP(stack_size, FRAME_SIZE);

	task->fpu = alloc_fpu_state();

	if(flags & TASK_KERNEL)
	{
		cpu_state->cs = KERNEL_CODE_SEGMENT;
		cpu_state->eflags = 0x202;
		cpu_state->ss = KERNEL_DATA_SEGMENT;

		task->stack_top = 0;
		task->stack_size = 0;
		
		cpu_state->rsp = task->kernel_esp;
	}
	else
	{
		cpu_state->cs = KERNEL_CODE_SEGMENT;
		cpu_state->eflags = 0x202;
		cpu_state->ss = KERNEL_DATA_SEGMENT;

		void* stack = task_alloc_stack(task, stack_size);
		if(!stack) return 0;

		task->stack_top = (uint64_t) stack + stack_size;
		task->stack_size = stack_size;

		cpu_state->rsp = USER_STACK_VADDR + stack_size - 8;
	}

	cpu_state->rbp = 0;
	cpu_state->rip = (uint64_t) entry;

	task->state = TASK_WAITING;
	task->rsp = cpu_state->rsp;

	insert_task(task);

	return task;
}

void* task_alloc_stack(Task* task, size_t size)
{
	void* stack = mm_alloc_pages(task->mm, (void*) USER_STACK_VADDR, size / PAGE_SIZE, P_PRESENT | P_RW | P_USER, REGION_STACK);
	return stack;
}

void* task_alloc_kstack(Task* task)
{
	void* kernel_stack = (void*) PHYS_TO_VIRT((uint64_t) mm_alloc_pages(task->mm, 0, 4, P_PRESENT | P_RW, 0));
	return kernel_stack;
}

//TODO this could probably do with a cleanup :) - too many special cases I feel like
uint64_t schedule(uint64_t esp, char yield) 
{
	CPUState* cpu = (CPUState*) esp;
	
	if(g_current_task == 0)
	{
		g_current_task = g_task_list;
		goto ctx_switch;
	}

	__asm__ volatile("fxsave64 (%0)" : : "r" (g_current_task->fpu) : "memory");

	if(g_task_list == 0)
	{
		g_current_task = idle;
		goto ctx_switch;
	}

	Task* start = g_current_task;

	if(!yield)
	{
		if(!(g_current_task->mm->flags & MM_KERNEL) && cpu->cs == KERNEL_CODE_SEGMENT) goto ctx_switch;
	}
	else
	{
		g_current_task = g_task_list;
		goto ctx_switch;
	}

	do
	{
		g_current_task = g_current_task->next ? g_current_task->next : g_task_list;

		if(g_current_task->state == TASK_READY || g_current_task->state == TASK_RUNNING)
		{
ctx_switch:
			g_tss.rsp[0] = g_current_task->kernel_stack_top;
			kernel_rsp_top = g_current_task->kernel_stack_top;
		
			__asm__ volatile("mov %%rax, %%cr3" : : "a" (VIRT_TO_PHYS((uint64_t) g_current_task->mm->pml4t)));
			if(g_current_task->fs_base)
			{
				__asm__ volatile("wrmsr" : : "c" (0xC0000100), "a" ((uint32_t) g_current_task->fs_base), "d" ((uint32_t)(g_current_task->fs_base >> 32)) : "memory");
			}

			__asm__ volatile("fxrstor64 (%0)" : : "r" (g_current_task->fpu) : "memory");
			return g_current_task->kernel_esp;
		}

	} while(g_current_task != start);

	return esp;
}

void wq_add(Task* task, WaitQueue* queue)
{
	sched_remove(task->pid);

	task->state = TASK_TERMINATED;

	if(!queue->head) queue->head = task;
	else
	{
		queue->head->next = task;
		queue->head = task;
	}
}

void wq_wakeup(WaitQueue* queue)
{
	Task* current = queue->head;

	while(current)
	{
		Task* tmp = current->next;
		insert_task(current);
		current->state = TASK_RUNNING;
		current = tmp;
	}

	queue->head = 0;
}
