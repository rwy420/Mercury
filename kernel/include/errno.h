#ifndef __MERCURY__ERRNO_H
#define __MERCURY__ERRNO_H

#define EPERM 		 1 // Operation not allowed
#define ENOENT 		 2 // No such file or directory
#define ESRCH 		 3 // No such process
#define EIO 		 5 // I/O error
#define E2BIG 		 7 // Arg list too long
#define ENOEXEC 	 8 // Bad executable
#define EBADF 		 9 // Invalid FD
#define ECHILD 		10 // Process has no children
#define ENOMEM 		12 // Out of memory
#define EACCES 		13 // Permission denied
#define EFAULT 		14 // Bad user pointer
#define EMFILE 		24 // FD table full
#define ENOTTY 		25 // Not a typewriter
#define EROFS 		30 // Read only FS
#define ENOSYS 		38 // Unhandled syscall

#endif
