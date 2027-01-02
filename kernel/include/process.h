#ifndef __MERCURY__PROCESS_H
#define __MERCURY__PROCESS_H

#define MAX_ARGS 	0x20
#define MAX_ARGS_STRLEN 0x200

#define ARCH_SET_FS 0x1002

#include <hardware/interrupts.h>

typedef struct
{
	char* argv[MAX_ARGS + 1];
	char* envp[MAX_ARGS + 1];
	char strings[MAX_ARGS_STRLEN];
} ExecArgs;

void syscall_exit(CPUState* cpu);
pid_t syscall_fork(CPUState* cpu);
pid_t syscall_vfork(CPUState* cpu);
int syscall_waitid(CPUState* cpu);
int syscall_execve(CPUState* cpu);
int syscall_wait4(CPUState* cpu);
int syscall_pause(CPUState* cpu);
int syscall_arch_prctl(CPUState* cpu);
int syscall_set_tid_address(CPUState* cpu);
void syscall_exit_group(CPUState* cpu);

pid_t fork();
pid_t vfork();
int execve(const char* path, const char* argv[], const char* envp[]);
void execve_leave(uint64_t entry, uint64_t esp, uint64_t cr3, uint64_t kstack_top); 

pid_t process_create(const char* path, int argc, char** argv);

#endif
