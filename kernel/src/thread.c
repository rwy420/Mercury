#include <multitasking.h>
#include <thread.h>

extern PageDirectory* g_kernel_pd;

Task* kthread_create(const char* name, void (*entry)(void))
{
	Task* task = create_task(entry, TASK_KERNEL, 0x1000, g_kernel_pd);
	task->state = TASK_RUNNING;

	return task;
}
