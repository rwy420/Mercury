#ifndef __MERCURY__FS__SYSCALL_H
#define __MERCURY__FS__SYSCALL_H

#include <hardware/interrupts.h>
#include <types.h>

size_t syscall_read(CPUState* cpu);
size_t syscall_write(CPUState* cpu);
int syscall_open(CPUState* cpu);
int syscall_close(CPUState* cpu);
int syscall_lseek(CPUState* cpu);

int syscall_getdents(CPUState* cpu);


#endif
