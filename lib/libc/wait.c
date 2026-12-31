#include "./wait.h"
#include "./syscall.h"

pid_t waitid(int which, pid_t pid, void* infop, int options, void* rusage)
{
	return syscall(0xF7, which, pid, (uint64_t) infop, options, (uint64_t) rusage);
}

pid_t wait4(pid_t pid, int* wstatus, int options, void* rusage)
{
	return syscall(0x3D, pid, (uint64_t) wstatus, options, (uint64_t) rusage, 0);
}
