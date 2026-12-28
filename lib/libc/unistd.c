#include "./unistd.h"
#include "./syscall.h"

void exit(int exit_code)
{
	syscall(0x3C, exit_code, 0, 0, 0, 0);
}

pid_t fork()
{
	return syscall(0x39, 0, 0, 0, 0, 0);
}

int execve(const char* path, char* argv[], char* envp[])
{
	return syscall(0x3B, (uint64_t) path, (uint64_t) argv, (uint64_t) envp, 0, 0); 
}
