#ifndef __MERCURY__MULTITASKING_H
#define __MERCURY__MULTITASKING_H

#define MAX_TASKS 	0xFF
#define KSTACK_SIZE	0x4000

#include <memory/paging.h>
#include <types.h>
#include <hardware/interrupts.h>
#include <memory/mm.h>

typedef enum
{
	TASK_KERNEL = 0x01,
} TASK_FLAGS;

typedef enum
{
	TASK_RUNNING,
	TASK_WAITING,
	TASK_READY,
	TASK_ZOMBIE,
	TASK_TERMINATED
} TASK_STATE;

typedef enum
{
	WAIT_IO,
	WAIT_CHILD
} WAIT_REASON;

typedef struct Task
{
	pid_t pid;
	MM* mm;
	uint64_t rsp;

	uint64_t fs_base;

	uint64_t stack_top;
	uint64_t stack_size;
	uint64_t kernel_esp;
	uint64_t kernel_stack_top;
	uint64_t brk_start, brk_end;
	uint32_t flags;
	void* fpu;
	TASK_STATE state;
	WAIT_REASON wait_reason;
	
	int exit_status;

	struct Task* parent;
	struct Task* next;
} __attribute__((packed)) Task;

typedef struct
{
	Task* head;
} WaitQueue;

void tasks_init();
void insert_task(Task* task);
void task_reap(Task* task);
Task* create_task(void(*entry)(), uint32_t flags, uint32_t stack_size, MM* mm);
void* task_alloc_stack(Task* task, size_t size);
void* task_alloc_kstack(Task* task);
void kill_task(Task* task);
uint64_t schedule(uint64_t esp, char yield);

void wq_add(Task* task, WaitQueue* queue);
void wq_wakeup(WaitQueue* queue);

#endif
