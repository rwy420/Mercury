#include "./wait.h"
#include "./syscall.h"

pid_t waitpid(pid_t pid, int* state, int options)
{
	return syscall(0x7, pid, (uint32_t) state, options, 0, 0);
}

pid_t wait4(pid_t pid, int wstatus, int options, void* rusage)
{
	return syscall(0x72, wstatus, options, (uint32_t) rusage, 0, 0);
}
