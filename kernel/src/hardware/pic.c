#include <hardware/pic.h>

void pic_remap(uint32_t offset1, uint32_t offset2)
{
	outb(PIC_1_COMMAND, 0x11);
	io_wait();
	outb(PIC_2_COMMAND, 0x11);
	io_wait();

	outb(PIC_1_DATA, offset1);
	io_wait();
	outb(PIC_2_DATA, offset2);
	io_wait();

	outb(PIC_1_DATA, 0x04);
	io_wait();
	outb(PIC_2_DATA, 0x02);
	io_wait();

	outb(PIC_1_DATA, PIC_ICW4_8086);
	io_wait();
	outb(PIC_2_DATA, PIC_ICW4_8086);
	io_wait();

	outb(PIC_1_DATA, 0xFC);
	io_wait();
	outb(PIC_2_DATA, 0xFF);
	io_wait();
}

void pic_disable()
{
	outb(PIC_1_DATA, 0xFF);
	outb(PIC_2_DATA, 0xFF);

}
