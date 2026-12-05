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
#include <exec/elf32/elf32loader.h>
#include <printf.h>
#include <vm.h>
#include <irqlock.h>

Task* task_list;
Task* g_current_task;

uint32_t next_id = 1;

extern TSS g_tss;
extern PageDirectory* g_kernel_pd;

void idle_task()
{
	uint32_t counter = 100;
	while(1)
	{
		dbgprintf("Task 1 0x%x\n", counter++);
		for(volatile uint32_t i = 0; i < 1000000; i++) for(volatile uint32_t i = 0; i < 1000; i++);
	}
}

void tasks_init()
{
	task_list = 0;
	g_current_task = 0;

	//create_task(idle_task, TASK_KERNEL, 0, 0);
}

static void insert_task(Task* task)
{
	task->id = next_id++;
	task->state = TASK_READY;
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

	stack_size = ALIGN_UP(stack_size, FRAME_SIZE);
	void* stack = alloc_frames(stack_size / FRAME_SIZE);
	task->stack_top = (uint32_t) stack;
	task->stack_size = stack_size;

	for(uint32_t i = (uint32_t) stack; i < (uint32_t) stack + stack_size; i += PAGE_SIZE)
	{
		map_page_pd_flags(g_kernel_pd, (void*) i, (void*) i, PDE_PRESENT | PDE_RW | PDE_USER);
		map_page_pd_flags((PageDirectory*) task->cr3, (void*) i, (void*) i, PDE_PRESENT | PDE_RW | PDE_USER);
	}

	memset(stack, 0x0, stack_size);
	
	void* kernel_stack = alloc_frames(4);
	for(uint32_t i = (uint32_t) kernel_stack; i < (uint32_t) kernel_stack + 4 * FRAME_SIZE; i += FRAME_SIZE) 
	{
		map_page_pd_flags((PageDirectory*) task->cr3, (void*) i, (void*) i, PDE_PRESENT | PDE_RW);
		map_page_pd_flags(g_kernel_pd, (void*) i, (void*) i, PDE_PRESENT | PDE_RW);
	}
	memset(kernel_stack, 0x0, 0x4000);

	CPUState* cpu_state = (CPUState*) (((uint32_t )kernel_stack) + 0x4000 - sizeof(CPUState)); // Where the task state will be saved
	task->kernel_stack_top = (uint32_t) cpu_state;
	task->kernel_esp = task->kernel_stack_top;

	cpu_state->esp = ((uint32_t) stack) + stack_size - 0x20;
	task->esp = cpu_state->esp;
	// Flags and segments
	if(flags & TASK_KERNEL)
	{
		cpu_state->cs = 0x08;
		cpu_state->eflags = 0x202;
		cpu_state->ss = 0x10;
	}
	else
	{
		cpu_state->cs = 0x1B;
		cpu_state->eflags = 0x202;
		cpu_state->ss = 0x23;
	}

	cpu_state->ebp = 0;
	cpu_state->eip = (uint32_t) entry;

	insert_task(task);

	return task;
}

static Task* sched_remove(uint8_t id)
{
	Task* prev = 0, *current = task_list;

	while(current)
	{
		if(current->id == id)
		{
			if(prev) prev->next = current->next;
			else task_list = current->next;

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
		free_frames((void*) task->kernel_stack_top - 4 * FRAME_SIZE, 4);
		free_frames((void*) task->kernel_stack_top - task->stack_size, task->stack_size / FRAME_SIZE);
		kfree(task);	
	}
	else dbgprintf("Tried to kill unknown task\n");
}

uint32_t schedule(uint32_t esp, char yield) 
{
	uint32_t lock = irq_lock();

	CPUState* cpu = (CPUState*) esp;
	set_pd(g_kernel_pd);

	pic_confirm(0x20);

	if(g_current_task == 0)
	{
		if(task_list == 0) panic("SCHEDULER HAS NO TASKS", cpu);

		g_current_task = task_list;
		goto ctx_switch;
	}

	g_current_task->kernel_esp = esp;

	Task* start = g_current_task;

	if(!yield)
		if(g_current_task->cr3 != (uint32_t) g_kernel_pd && !((cpu->cs & 3) == 3)) goto ctx_switch; // Don't switch away from a user process that's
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

			g_tss.esp0 = g_current_task->kernel_stack_top;
			__asm__ __volatile__("movl %%EAX, %%CR3" : : "a" (g_current_task->cr3));
			irq_unlock(lock);
			return (uint32_t) g_current_task->kernel_esp;
		}

	} while(g_current_task != start);

	irq_unlock(lock);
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
		current->state = TASK_RUNNING;
		insert_task(current);
		current = current->next;
	}
}
