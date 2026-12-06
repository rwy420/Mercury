#ifndef __MERCURY__THREAD_H
#define __MERCURY__THREAD_H

#include <multitasking.h>

Task* kthread_create(const char* name, void (*entry)(void));

#endif
