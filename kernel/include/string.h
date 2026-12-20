#ifndef __MERCURY__STRING_H
#define __MERCURY__STRING_H

#include <types.h>

void* memset(void* dest, uint8_t val, size_t len);
void* memmove(void* dest, const void* src, size_t len);
void* memcpy(void* dest, const void* src, size_t len);
int strcmp(const char* a, const char* b);
size_t strlen(const char* str);
int memcmp(const void* a, const void* b, size_t len);

void to_uppercase(char* str, size_t len);

#endif
