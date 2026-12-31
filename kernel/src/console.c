#include <console.h>
#include <chardev.h>
#include <dev.h>
#include <printf.h>
#include <vm.h>
#include <ringbuffer.h>
#include <string.h>
#include <multitasking.h>
#include <irqlock.h>
#include <vesa.h>

static Device console_dev;
static CharDev console_char_dev;
static CharDevOps console_ops = {.read = console_read, .write = console_write};
static WaitQueue console_queue;
static ringbuffer_t console_ringbuffer;
static char console_buffer[128];

extern volatile Task* g_current_task;
extern VesaInfo g_vesa_info;

static void echo(char c)
{
	vesa_putc_inc(c);
}

static char key_buffer[128];
static uint16_t len;

static void echo_erase()
{
	echo('\b');
	echo(' ');
	echo('\b');
}

void console_input(char c)
{
	if(c == '\n')
	{
		echo('\n');
		key_buffer[len++] = '\n';

		for(int i = 0; i < len; i++)
		{
			ringbuffer_push(&console_ringbuffer, key_buffer[i]);
		}

		wq_wakeup(&console_queue);

		len = 0;
	}
	else if(c == '\b')
	{
		if(len)
		{
			echo_erase();
			len--;
		}
	}
	else if(len < sizeof(key_buffer))
	{
		echo(c);
		key_buffer[len++] = c;
	}
}

void console_init()
{
	memcpy(console_dev.name, "console", 8);
	console_dev.data = &console_char_dev;
	console_dev.attributes = 0x01;
	console_char_dev.ops = &console_ops;

	device_register(&console_dev);
	ringbuffer_init(&console_ringbuffer, console_buffer, 128);
}

int console_read(uint32_t dev, void* buffer, size_t size)
{
	uint32_t lock = irq_lock();

	while(ringbuffer_empty(&console_ringbuffer))
	{
		g_current_task->wait_reason = WAIT_IO;
		wq_add(g_current_task, &console_queue);
		__asm__("int $0x81");
	}


	char* current = buffer;
	size_t read = 0;

	while(read < size)
	{
		ringbuffer_pop(&console_ringbuffer, current);
	
		if(*current == '\n') break;

		read++;
		current++;
	}

	irq_unlock(lock);
	return read;
}

int console_write(uint32_t dev, void* buffer, size_t size)
{
	kprintf(buffer); //TODO: this sucks
	return size;
}

int console_get_win_size(WinSize* buffer)
{
	buffer->ws_row = g_vesa_info.nrows;
	buffer->ws_col = g_vesa_info.ncols;
	buffer->ws_xpixel = g_vesa_info.fb_width;
	buffer->ws_ypixel = g_vesa_info.fb_height;

	return 0;
}
