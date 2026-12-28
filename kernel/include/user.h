#ifndef __MERCURY__USER_H
#define __MERCURY__USER_H

#include <types.h>

size_t copy_from_user(void* dest, void* src, size_t len);
size_t strncpy_from_user(void* dest, void* src, size_t len);
size_t copy_to_user(void* dest, void* src, size_t len);

size_t userland_copy(void* dest, void* src, size_t len);
size_t userland_strncpy(void* dest, void* src, size_t len);

//TODO: in the page fault handler, check whether pf happened at *_crit and if so, continue exeution at userland_copy_stop
// 	also read the bookmarked article on the access flags i can use for EXTRA safety :)

void userland_copy_crit();
void userland_strncpy_crit();
void userland_copy_stop();

#endif
