#include <kernel.h>
#include <printf.h>
#include <thread.h>
#include <multiboot.h>
#include <syscall.h>
#include <fd.h>
#include <vesa.h>
#include <process.h>
#include <multitasking.h>
#include <types.h>
#include <panic.h>
#include <exec/elf32/elf32loader.h>
#include <memory/gdt.h>
#include <driver/driver.h>
#include <driver/vga/vga.h>
#include <driver/ps2/ps2keyboard.h>
#include <driver/ata/ata.h>
#include <hardware/interrupts.h>
#include <hardware/pci.h>
#include <hardware/pit.h>
#include <memory/heap.h>
#include <memory/common.h>
#include <memory/paging.h>
#include <memory/frames.h>
#include <memory/layout.h>
#include <fs/disk.h>
#include <fs/syscall.h>
#include <faults.h>
#include <fs/vfs/vfs.h>
#include <fs/devfs/devfs.h>
#include <fs/initrd.h>
#include <printf.h>
#include <console.h>

extern uint8_t ld_kernel_start;
extern uint8_t ld_kernel_end;

extern uint32_t g_ms_since_init;

extern Task* g_current_task;

uint32_t kernel_start_address;
uint32_t kernel_end_address;
uint32_t mem_manager_end;

VesaInfo g_vesa_info;
multiboot_module_t* multiboot_modules;

extern PageDirectory* g_kernel_pd;

static void v_kernel_init();
static void kthread_init();

void kernel_init(uint32_t multiboot, uint32_t magic)
{
	kernel_start_address = (uint32_t) &ld_kernel_start;
	kernel_end_address = ALIGN_UP((uint32_t) &ld_kernel_end, PAGE_SIZE);

	mb_confirm(multiboot, magic);
	mb_get_kernel_syms();

	mb_get_vesa(&g_vesa_info);
   
	paging_init();

	// Calculate the address of v_kernel_start in the higher half once mapped
	void(*_v_kernel_init)(void) = (void*) KERNEL_VADDR + (uint32_t) &v_kernel_init;

	size_t heap_size = 0x1000000;
	uint32_t heap_start = 0xC0300000; //TODO: Calculate an address, need to do this so GRUB's kernel SHDR's don't get overwriten

	uint32_t heap_max = heap_init(heap_start, heap_size);

	vesa_init();
	// Identity map the VESA framebuffer
	vesa_map(g_kernel_pd);
	vesa_clear();

	kprintf("<GRUB> VESA resolution set to %ux%u\n", g_vesa_info.fb_width, g_vesa_info.fb_height);

	multiboot_modules = mb_init_modules();

	kprintf("<Mercury> Loading Mercury kernel... \n");
	kprintf("<Mercury> kernel_init is mapped to 0x%x\n", (uint32_t) _v_kernel_init);
	kprintf("<Mercury> Kernel heap of %u MB initialized\n", (uint32_t) heap_size / 0x400 / 0x400);
	kprintf("<Mercury> Kernel heap mapped up to 0x%x\n", (uint32_t) heap_max);
	kprintf("<Mercury> Switching to higher half\n");

	_v_kernel_init();
}

void v_kernel_init()
{
	segments_install_gdt();
	install_idt();
	pit_init(250);
	
	register_syscall_handler(0x01, (syscall_t) syscall_exit);
	register_syscall_handler(0x02, (syscall_t) syscall_fork);
	register_syscall_handler(0x03, (syscall_t) syscall_read);
	register_syscall_handler(0x04, (syscall_t) syscall_write);
	register_syscall_handler(0x05, (syscall_t) syscall_open);
	register_syscall_handler(0x06, (syscall_t) syscall_close);
	register_syscall_handler(0x07, (syscall_t) syscall_waitpid);
	register_syscall_handler(0x0B, (syscall_t) syscall_execve);
	register_syscall_handler(0x13, (syscall_t) syscall_lseek);
	register_syscall_handler(0x72, (syscall_t) syscall_wait4);
	register_syscall_handler(0x8D, (syscall_t) syscall_getdents);
	

	kprintf("<Mercury> Syscalls registered\n");

	register_interrupt_handler(0x00, (isr_t) handle_de);
	register_interrupt_handler(0x01, (isr_t) handle_db);
	register_interrupt_handler(0x02, (isr_t) handle_nmi);
	register_interrupt_handler(0x03, (isr_t) handle_bp);
	register_interrupt_handler(0x04, (isr_t) handle_of);
	register_interrupt_handler(0x05, (isr_t) handle_br);
	register_interrupt_handler(0x06, (isr_t) handle_ud);
	register_interrupt_handler(0x07, (isr_t) handle_nm);
	register_interrupt_handler(0x08, (isr_t) handle_df);
	register_interrupt_handler(0x0A, (isr_t) handle_ts);
	register_interrupt_handler(0x0B, (isr_t) handle_np);
	register_interrupt_handler(0x0C, (isr_t) handle_ss);
	register_interrupt_handler(0x0D, (isr_t) handle_gp);
	register_interrupt_handler(0x0E, (isr_t) handle_pf);
	register_interrupt_handler(0x10, (isr_t) handle_mf);
	register_interrupt_handler(0x11, (isr_t) handle_ac);
	register_interrupt_handler(0x12, (isr_t) handle_mc);
	register_interrupt_handler(0x13, (isr_t) handle_xm);
	register_interrupt_handler(0x14, (isr_t) handle_ve);
	register_interrupt_handler(0x15, (isr_t) handle_cp);
	register_interrupt_handler(0x1C, (isr_t) handle_hv);
	register_interrupt_handler(0x1D, (isr_t) handle_vc);
	register_interrupt_handler(0x1E, (isr_t) handle_sx);

	register_interrupt_handler(0x80, (isr_t) syscall);

	size_t frame_allocator_size = 0x40000000;
	uint32_t frame_allocator_start = FRAME_ALLOC_PADDR;

	frame_allocator_init(frame_allocator_start, frame_allocator_size);
	kprintf("<Mercury> Frame allocator of %u MB initialized\n", (uint32_t) frame_allocator_size / 0x400 / 0x400);
	
	tasks_init();

	if(!kthread_create("init", kthread_init)) panic("Could not create init process", 0);

	pit_set_schedule(1);

	while(1);
}

void kthread_init()
{
	kprintf("<PCI> Enumerating PCI devices\n");
	pci_enumerate_devices();

	kprintf("<PCI> Initializing devices\n");
	init_devices();

	console_init();

	vfs_init();
	//load_initrd();

	//TODO: Make a list of FDs for each task so they can be passed down to any child processes
	open("/dev/console");
	open("/dev/console"); //TODO: Create a "dup" and use that instead
	open("/dev/console");

	uint8_t ps2_keyboard = create_driver("PS2-KB", KEYBOARD, 0, ps2_kb_enable, ps2_kb_disable, 0);
	enable_all_drivers();

	kprintf("<Mercury> Startup done\n");

	vesa_clear();
	kprintf(STARTTEXT, VNAME, __DATE__, __TIME__);

	int err = execve("/bin/sh", 0, 0);
	kprintf("Could not execute /bin/sh");
	
	while(1);
}
