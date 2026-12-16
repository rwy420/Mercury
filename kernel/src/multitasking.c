#include <thread.h>
#include <panic.h>
#include <memory/paging.h>
#include <types.h>
#include <memory/frames.h>
#include <multitasking.h>
#include <hardware/interrupts.h>
#include <hardware/pit.h>
#include <memory/common.h>
#include <memory/heap.h>
#include <memory/gdt.h>
#include <memory/layout.h>
#include <exec/elf32/elf32loader.h>
#include <printf.h>
#include <vm.h>
#include <irqlock.h>

Task* task_list;
volatile Task* g_current_task;

uint32_t next_id = 0;

extern TSS g_tss;
extern PageDirectory* g_kernel_pd;

void idle_task()
{
	for(;;) __asm__ volatile("sti; hlt");
}

static Task* idle;

void tasks_init()
{
	task_list = 0;
	g_current_task = 0;

	idle = kthread_create("idle", idle_task);
	idle->state = TASK_WAITING;
}

void insert_task(Task* task)
{
	if(!task->id) task->id = next_id++;
	task->next = 0;

	if(task_list == 0)
	{
		task_list = task;
	}
	else
	{
		Task* t = task_list;
		while(t->next) t = t->next;
		t->next = task;
	}
}

static Task* sched_remove(uint8_t id)
{
	Task* prev = 0, *current = task_list;

	while(current)
	{
		if(current->id == id)
		{
			if(prev && current->next) prev->next = current->next;
			else if(current->next) task_list = current->next;
			else task_list = 0;

			current->next = 0;

			return current;
		}

		prev = current;
		current = current->next;
	}

	return 0;
}

void kill_task(uint8_t id)
{
	Task* task = sched_remove(id);

	if(task)
	{
		free_task_stack(task);
		kfree(task);
	}

	else dbgprintf("Tried to kill unknown task\n");
}

Task* create_task(void entry(), uint32_t flags, uint32_t stack_size, PageDirectory* pd)
{
	if(next_id > MAX_TASKS) return 0;
	if(stack_size == 0) stack_size = PAGE_SIZE; // Task stack size will default to smallest size, which is the size of one page

	Task* task = (Task*) kmalloc(sizeof(Task));
	if(!task) return 0;
	memset(task, 0, sizeof(Task));	

	task->flags = flags;

	// Tasks that don't belong to the kernel will get their own page directory to isolate them from other non-kernel tasks
	if(pd == 0 && flags & TASK_KERNEL)
	{
		task->cr3 = (uint32_t) g_kernel_pd;
	}
	else if(pd == 0 && !(flags & TASK_KERNEL))
	{
		kprintf("<Mercury> Can't create non-kernel task with zero PD\n");
		return 0;
	}
	else
	{
		task->cr3 = (uint32_t) pd;
	}

	void* kernel_stack = task_alloc_kstack(task);

	CPUState* cpu_state = (CPUState*) virtual_to_physical((void*) ((uint32_t) kernel_stack) + KSTACK_SIZE - sizeof(CPUState)); 

	task->kernel_stack_top = ((uint32_t) kernel_stack) + KSTACK_SIZE;
	task->kernel_esp = (uint32_t) cpu_state;

	stack_size = ALIGN_UP(stack_size, FRAME_SIZE);

	if(flags & TASK_KERNEL)
	{
		cpu_state->cs = 0x08;
		cpu_state->eflags = 0x202;
		cpu_state->ss = 0x10;

		task->stack_top = 0;//task->kernel_stack_top;
		task->stack_size = 0;//KSTACK_SIZE;
		
		cpu_state->esp = task->kernel_esp;
	}
	else
	{
		cpu_state->cs = 0x1B;
		cpu_state->eflags = 0x202;
		cpu_state->ss = 0x23;

		void* stack = task_alloc_stack(task, stack_size);
		if(!stack) return 0;

		task->stack_top = (uint32_t) stack + stack_size;
		task->stack_size = stack_size;

		cpu_state->esp = USER_STACK_VADDR + stack_size - 0x20;
	}

	cpu_state->ebp = 0;
	cpu_state->eip = (uint32_t) entry;

	task->state = TASK_WAITING;
	task->esp = cpu_state->esp;

	insert_task(task);

	return task;
}

void free_task_stack(Task* task)
{
	void* kernel_stack = (void*) task->kernel_stack_top - 4 * FRAME_SIZE;
	void* stack = (void*) task->stack_top - task->stack_size;

	//TODO: Need to call free_task when g_current_task != task_to_free because the kernel stack is still in use
	//free_pages((PageDirectory*) task->cr3, kernel_stack, 4);
	free_pages(g_kernel_pd, stack, task->stack_size / FRAME_SIZE);
		
	//unmap_area((PageDirectory*) task->cr3, kernel_stack, 4);
	unmap_area((PageDirectory*) task->cr3, (void*) USER_STACK_VADDR, task->stack_size / FRAME_SIZE);
}

void* task_alloc_stack(Task* task, size_t size)
{
	void* stack = alloc_pages(g_kernel_pd, size / FRAME_SIZE, PTE_PRESENT | PTE_RW | PTE_USER);

	if(!stack) return 0;

	map_area((PageDirectory*) task->cr3, stack, (void*) USER_STACK_VADDR, size / FRAME_SIZE,
			PTE_PRESENT | PTE_RW | PTE_USER);
	
	return stack;
}

void* task_alloc_kstack(Task* task)
{
	/*void* kernel_stack = alloc_pages(g_kernel_pd, KSTACK_SIZE / PAGE_SIZE, PTE_PRESENT | PTE_RW);

	if(!kernel_stack) return 0;

	map_area((PageDirectory*) task->cr3, kernel_stack, kernel_stack, KSTACK_SIZE / PAGE_SIZE,
			PTE_PRESENT | PTE_RW);*/


	// TODO: Need a valloc() function to allocate kernel stacks at 0xC0000000+. This is because we switch task cr3's when the esp is still at
	// the prior task's esp. This causes a page fault since that stack is not mapped in the new cr3's PD. kmalloc is a temporary fix since the
	// kernel stack is available from all PD's.

	void* kernel_stack = kmalloc_aligned(PAGE_SIZE, KSTACK_SIZE);

	return kernel_stack;
}

uint32_t schedule(uint32_t esp, char yield) 
{
	CPUState* cpu = (CPUState*) esp;

	if(task_list == 0)
	{
		g_current_task = idle;
		goto ctx_switch;
	}

	if(g_current_task == 0)
	{
		g_current_task = task_list;
		goto ctx_switch;
	}

	Task* start = g_current_task;

	if(!yield)
		if(g_current_task->cr3 != (uint32_t) g_kernel_pd && cpu->cs == KERNEL_CODE_SEGMENT) goto ctx_switch; // Don't switch away from a user process that's
																								// inside a syscall
	//TODO: Consider cooperative ring0 code

	do
	{
		g_current_task = g_current_task->next ? g_current_task->next : task_list;

		if(g_current_task->state == TASK_READY || g_current_task->state == TASK_RUNNING)
		{
ctx_switch:
			if(!(g_current_task->flags & TASK_KERNEL))
			{
				__asm__ volatile("mov $0x23, %AX");
				__asm__ volatile("mov %AX, %DS");
				__asm__ volatile("mov %AX, %ES");
				__asm__ volatile("mov %AX, %FS");
				__asm__ volatile("mov %AX, %GS");
			}

			if(g_current_task->id == 2) __asm__("xchg %bx, %bx");

			g_tss.esp0 = g_current_task->kernel_stack_top;
			__asm__ volatile("movl %%EAX, %%CR3" : : "a" (g_current_task->cr3));
			return (uint32_t) g_current_task->kernel_esp;
		}

	} while(g_current_task != start);

	return esp;
}

void wq_add(Task* task, WaitQueue* queue)
{
	sched_remove(task->id);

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
