#ifndef __MERCURY__UNAME_H
#define __MERCURY__UNAME_H

#define UTS_LEN 64

#include <hardware/interrupts.h>

typedef struct
{
	char sysname[UTS_LEN + 1];
	char nodename[UTS_LEN + 1];
	char release[UTS_LEN + 1];
	char version[UTS_LEN + 1];
	char machine[UTS_LEN + 1];
	char domainname[UTS_LEN + 1];
} UtsName;

int syscall_uname(CPUState* cpu);

#endif
