#ifndef __MERCURY__MULTITASKING_H
#define __MERCURY__MULTITASKING_H

#define MAX_TASKS			0xFF
#define KSTACK_SIZE			0x4000
#define STACK_VIRTUAL		0xBFF00000
//#define KSTACK_VIRTUAL		0xBFE00000

#include <memory/paging.h>
#include <types.h>
#include <hardware/interrupts.h>

typedef enum
{
	TASK_KERNEL = 0x01,
} TASK_FLAGS;

typedef enum
{
	TASK_RUNNING,
	TASK_WAITING,
	TASK_READY,
	TASK_TERMINATED
} TASK_STATE;

typedef struct Task
{
	uint8_t id;
	uint32_t esp;
	uint32_t stack_top;
	uint32_t stack_size;
	uint32_t kernel_esp;
	uint32_t kernel_stack_top;
	uint32_t cr3;
	uint32_t flags;
	TASK_STATE state;
	struct Task* next;
} __attribute__((packed)) Task;

typedef struct
{
	Task* head;
} WaitQueue;

void tasks_init();
Task* create_task(void(*entry)(), uint32_t flags, uint32_t stack_size, PageDirectory* pd);
void free_task_stack(Task* task);
void* task_alloc_stack(Task* task, size_t size);
void* task_alloc_kstack(Task* task);
void kill_task(uint8_t id);
uint32_t schedule(uint32_t esp, char yield);

void wq_add(Task* task, WaitQueue* queue);
void wq_wakeup(WaitQueue* queue);

#endif
