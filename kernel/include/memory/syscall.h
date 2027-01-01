#ifndef __MERCURY__MEMORY__SYSCALL_H
#define __MERCURY__MEMORY__SYSCALL_H

#define PROT_NONE 	0x00
#define PROT_READ 	0x01
#define PROT_WRITE 	0x02
#define PROT_EXEC 	0x04

#define MAP_SHARED 	0x01
#define MAP_PRIVATE 	0x02
#define MAP_FIXED 	0x10
#define MAP_ANONYMOUS 	0x20

#include <types.h>
#include <hardware/interrupts.h>

void* syscall_mmap(CPUState* cpu);
uint64_t syscall_brk(CPUState* cpu);

#endif
