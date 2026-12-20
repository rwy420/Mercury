#include <multitasking.h>
#include <thread.h>
#include <memory/mm.h>

extern PageDirectory* g_kernel_pd;

Task* kthread_create(const char* name, void (*entry)(void))
{
	MM* mm = mm_create(MM_KERNEL);

	if(!mm) return 0;

	Task* task = create_task(entry, TASK_KERNEL, 0x1000, mm);
	task->state = TASK_RUNNING;

	return task;
}
