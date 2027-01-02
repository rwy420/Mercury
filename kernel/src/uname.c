#include <uname.h>
#include <user.h>
#include <errno.h>
#include <kernel.h>

UtsName mercury_utsname =
{
	.sysname = "Mercury",
	.nodename = "",
	.release = "",
	.version = VNAME,
	.machine = "x86-64",
	.domainname = ""
};

int syscall_uname(CPUState* cpu)
{
	if(copy_to_user((void*) cpu->rdi, &mercury_utsname, sizeof(UtsName))) return -ENOMEM;

	return 0;
}
