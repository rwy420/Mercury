#ifndef __MERCURY__PROCESS_H
#define __MERCURY__PROCESS_H

#define MAX_ARGS 0x20

#include <hardware/interrupts.h>

void syscall_exit(CPUState* cpu);
int syscall_fork(CPUState* cpu);
int syscall_waitpid(CPUState* cpu);
int syscall_execve(CPUState* cpu);
int syscall_wait4(CPUState* cpu);

int fork();

int process_create(const char* path, int argc, char** argv);
int execve(const char* path, const char* argv[], const char* envp[]);

void execve_leave(uint32_t entry, uint32_t esp, uint32_t cr3, uint32_t kstack_top); 

#endif
