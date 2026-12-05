#include <console.h>
#include <chardev.h>
#include <dev.h>
#include <printf.h>
#include <vm.h>
#include <memory/common.h>
#include <multitasking.h>
#include <irqlock.h>

static Device console_dev;
static CharDev console_char_dev;
static CharDevOps console_ops = {.read = console_read, .write = console_write};
static WaitQueue console_queue;

extern Task* g_current_task;

void console_init()
{
	memcpy(console_dev.name, "console", 8);
	console_dev.data = &console_char_dev;
	console_dev.attributes = 0x01;
	console_char_dev.ops = &console_ops;

	device_register(&console_dev);
}

int console_read(uint32_t dev, void* buffer, size_t size)
{
	uint32_t lock = irq_lock();

	while(1)
	{
		wq_add(g_current_task, &console_queue);
		dbgprintf("Task %u in console queue, yielding\n", g_current_task->id);
		__asm__("int $0x81");
	}

	irq_unlock(lock);
	return 0;
}

int console_write(uint32_t dev, void* buffer, size_t size)
{
	kprintf(buffer); //TODO: this sucks
	return 0;
}
