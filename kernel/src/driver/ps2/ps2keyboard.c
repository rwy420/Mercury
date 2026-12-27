#include <driver/ps2/ps2keyboard.h>
#include <memory/heap.h>
#include <hardware/apic.h>
#include <hardware/interrupts.h>
#include <printf.h>
#include <irqlock.h>
#include <console.h>

static char keymap[] = 
{
	0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
	0, 0, '\b', 0, 'q', 'w', 'e', 'r', 't', 'z', 'u', 'i', 'o', 'p',
	0, 0, '\n', 0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 
	0, 0, 0, 0, 0, 'y', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '-',
	0, 0, 0, ' '
};

static char keymap_shift[] = 
{
	0, 0, '!', '"', 0, '$', '%', '&', '/', '(', ')', '=',
	0, 0, '\b', 0, 'Q', 'E', 'E', 'R', 'T', 'Z', 'U', 'I', 'O', 'P',
	0, 0, '\n', 0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 
	0, 0, 0, 0, 0, 'Y', 'X', 'C', 'V', 'B', 'N', 'M', ';', ':', '_',
	0, 0, 0, ' '
};

static char* active_keymap;

static void handle_interrupt()
{
	uint8_t key = inb(PS2KB_DATA_PORT);

	if(key == 0x2A || key == 0x36) active_keymap = keymap_shift;
	if(key == 0xAA || key == 0xB6) active_keymap = keymap;

	if(key <= sizeof(keymap) && active_keymap[key])
	{
		uint32_t lock = irq_lock();

		char c = active_keymap[key];
		console_input(c);

		irq_unlock(lock);
	}

	apic_confirm();
}

void ps2_kb_enable()
{
	active_keymap = keymap;
	register_interrupt_handler(0x21, (isr_t) handle_interrupt);

	while(inb(PS2KB_COMMAND_PORT) & 1) inb(PS2KB_DATA_PORT);

	outb(PS2KB_COMMAND_PORT, 0xAE);

	outb(PS2KB_COMMAND_PORT, 0x20);
	uint8_t status = (inb(PS2KB_DATA_PORT) | 1) & ~0x10;
	outb(PS2KB_COMMAND_PORT, 0x60);
	outb(PS2KB_DATA_PORT, status);
	outb(PS2KB_DATA_PORT, 0xF4);	
}

void ps2_kb_disable()
{
}
