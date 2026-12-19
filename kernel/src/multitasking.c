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

Task* g_task_list;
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
	g_task_list = 0;
	g_current_task = 0;

	idle = kthread_create("idle", idle_task);
	idle->state = TASK_WAITING;
}

void insert_task(Task* task)
{
	if(!task->id) task->id = next_id++;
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

static Task* sched_remove(uint8_t id)
{
	Task* prev = 0, *current = g_task_list;

	while(current)
	{
		if(current->id == id)
		{
			// There always will be a prev since task 0 / init won't get removed
			if(current->next) prev->next = current->next;
			else prev->next = 0;

			return current;
		}

		prev = current;
		current = current->next;
	}

	return 0;
}

void task_reap(Task* task)
{
	if(!sched_remove(task->id))
	{
		dbgprintf("Tried to reap unknown task %u\n", task->id);
		return;
	}

	if(task == g_current_task)
	{
		dbgprintf("Tried to reap active task\n");
		return;
	}


	void* kernel_stack = (void*) task->kernel_stack_top - KSTACK_SIZE;
	kfree(kernel_stack);
	free_task_stack(task);

	//TODO free code and data
	kfree(task);
}

void kill_task(Task* task)
{
	task->state = TASK_ZOMBIE;
}

Task* create_task(void entry(), uint32_t flags, uint32_t stack_size, PageDirectory* pd)
{
	if(next_id > MAX_TASKS) return 0;
	if(stack_size == 0) stack_size = PAGE_SIZE;
	
	Task* task = (Task*) kmalloc(sizeof(Task));
	if(!task) return 0;
	memset(task, 0, sizeof(Task));	

	task->flags = flags;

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

		task->stack_top = 0;
		task->stack_size = 0;
		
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

	void* kernel_stack = kmalloc( KSTACK_SIZE);

	return kernel_stack;
}

//TODO this could probably do with a cleanup :) - too many special cases I feel like
uint32_t schedule(uint32_t esp, char yield) 
{
	CPUState* cpu = (CPUState*) esp;

	if(g_task_list == 0)
	{
		g_current_task = idle;
		goto ctx_switch;
	}

	if(g_current_task == 0)
	{
		g_current_task = g_task_list;
		goto ctx_switch;
	}

	Task* start = g_current_task;

	if(!yield)
	{
		if(g_current_task->cr3 != (uint32_t) g_kernel_pd && cpu->cs == KERNEL_CODE_SEGMENT) goto ctx_switch;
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
			if(!(g_current_task->flags & TASK_KERNEL))
			{
				__asm__ volatile("mov $0x23, %AX");
				__asm__ volatile("mov %AX, %DS");
				__asm__ volatile("mov %AX, %ES");
				__asm__ volatile("mov %AX, %FS");
				__asm__ volatile("mov %AX, %GS");
			}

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
