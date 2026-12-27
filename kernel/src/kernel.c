#include <kernel.h>
#include <printf.h>
#include <multiboot.h>
#include <syscall.h>
#include <fd.h>
#include <vesa.h>
#include <process.h>
#include <multitasking.h>
#include <types.h>
#include <panic.h>
#include <thread.h>
#include <tss.h>
#include <timer.h>
#include <memory/gdt.h>
#include <driver/driver.h>
#include <driver/vga/vga.h>
#include <driver/ps2/ps2keyboard.h>
#include <driver/ata/ata.h>
#include <hardware/interrupts.h>
#include <hardware/pci.h>
#include <hardware/apic.h>
#include <memory/heap.h>
#include <string.h>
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
#include <acpi/acpi.h>

extern uint8_t ld_kernel_start;
extern uint8_t ld_kernel_end;

extern Task* g_current_task;

uint64_t kernel_start_address;
uint64_t kernel_end_address;

VesaInfo g_vesa_info;
multiboot_module_t* multiboot_modules;

extern PML4T* g_kernel_pmlt4;

static void kthread_init();

void kernel_init(uint32_t multiboot, uint32_t magic)
{
	mb_confirm(multiboot, magic);
	kernel_start_address = (uint64_t) &ld_kernel_start;
	kernel_end_address = ALIGN_UP((uint64_t) &ld_kernel_end, PAGE_SIZE);

	paging_init();

	register_interrupt_handler(0x20, (isr_t) timer_handle_interrupt);

	gdt_reload();
	install_tss();
	install_idt();

	mb_get_vesa(&g_vesa_info);
	vesa_init();
	vesa_clear();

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

	if(acpi_init())
	{
		kprintf("<ACPI> ACPI initialization failed\n");
	}

	if(enable_local_apic())
	{
		kprintf("<APIC> APIC initialization failed\n");
	}

	enable_syscalls();

	//mb_get_kernel_syms(); //FIXME
 
	size_t heap_size = 0x1000000;
	heap_init(kernel_end_address, heap_size);

	kprintf("<GRUB> VESA resolution set to %ux%u\n", g_vesa_info.fb_width, g_vesa_info.fb_height);

	multiboot_modules = mb_init_modules();

	kprintf("<Mercury> Loading Mercury kernel... \n");
	kprintf("<Mercury> Kernel heap of %u MB initialized\n", (uint32_t) heap_size / 0x400 / 0x400);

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

	register_interrupt_handler(0x80, (isr_t) syscall);

	tasks_init();

	if(!kthread_create("init", kthread_init)) panic("Could not create init process", 0);

	timer_set_schedule(1);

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
