#ifndef __MERCURY__SYSCALLS_H
#define __MERCURY__SYSCALLS_H

#include <hardware/interrupts.h>
#include <types.h>

typedef uint64_t (*syscall_t)(CPUState* cpu);

void enable_syscalls();
void register_syscalls();

void syscall(CPUState* cpu);
void register_syscall_handler(uint32_t syscall, syscall_t handler);

#endif
