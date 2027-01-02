#include <syscall.h>
#include <hardware/interrupts.h>
#include <fs/syscall.h>
#include <memory/syscall.h>
#include <printf.h>
#include <process.h>
#include <errno.h>
#include <dev.h>
#include <uname.h>

#include <vm.h>

static syscall_t handlers[256];

void register_syscalls()
{
	register_syscall_handler(0x00, (syscall_t) syscall_read);
	register_syscall_handler(0x01, (syscall_t) syscall_write);
	register_syscall_handler(0x02, (syscall_t) syscall_open);
	register_syscall_handler(0x03, (syscall_t) syscall_close);
	register_syscall_handler(0x04, (syscall_t) syscall_stat);
	register_syscall_handler(0x08, (syscall_t) syscall_lseek);
	register_syscall_handler(0x09, (syscall_t) syscall_mmap);
	register_syscall_handler(0x0C, (syscall_t) syscall_brk);
	register_syscall_handler(0x10, (syscall_t) syscall_ioctl);
	register_syscall_handler(0x14, (syscall_t) syscall_writev);
	register_syscall_handler(0x22, (syscall_t) syscall_pause);
	register_syscall_handler(0x39, (syscall_t) syscall_fork);
	register_syscall_handler(0x3A, (syscall_t) syscall_vfork);
	register_syscall_handler(0x3B, (syscall_t) syscall_execve);
	register_syscall_handler(0x3C, (syscall_t) syscall_exit);
	register_syscall_handler(0x3D, (syscall_t) syscall_wait4);
	register_syscall_handler(0x3F, (syscall_t) syscall_uname);
	register_syscall_handler(0x48, (syscall_t) syscall_fcntl);
	register_syscall_handler(0x4E, (syscall_t) syscall_getdents);
	register_syscall_handler(0xF7, (syscall_t) syscall_waitid);
	register_syscall_handler(0x9E, (syscall_t) syscall_arch_prctl);
	register_syscall_handler(0xE7, (syscall_t) syscall_exit_group);
	register_syscall_handler(0xDA, (syscall_t) syscall_set_tid_address);
}

void syscall(CPUState* cpu)
{
	uint64_t syscall = cpu->rax;
	uint64_t ret = -ENOSYS;

	if(handlers[syscall])
	{
		ret = handlers[syscall](cpu);
	}

	if(ret == -ENOSYS) dbgprintf("ENOSYS: %x\n", syscall);

	cpu->rax = ret;
}

void register_syscall_handler(uint32_t syscall, syscall_t handler)
{
	if(syscall <= 0xFF) handlers[syscall] = handler;
}
