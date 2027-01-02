#ifndef __MERCURY__FS__SYSCALL_H
#define __MERCURY__FS__SYSCALL_H

#include <hardware/interrupts.h>
#include <types.h>

ssize_t syscall_read(CPUState* cpu);
ssize_t syscall_write(CPUState* cpu);
int syscall_open(CPUState* cpu);
int syscall_close(CPUState* cpu);
int syscall_lseek(CPUState* cpu);
int syscall_stat(CPUState* cpu);
ssize_t syscall_writev(CPUState* cpu);
int syscall_fcntl(CPUState* cpu);

ssize_t syscall_getdents(CPUState* cpu);

#endif
