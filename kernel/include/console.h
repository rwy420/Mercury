#ifndef __MERCURY__CONSOLE_H
#define __MERCURY__CONSOLE_H

#include <types.h>

void console_input(char c);
void console_init();
int console_read(uint32_t dev, void* buffer, size_t size);
int console_write(uint32_t dev, void* buffer, size_t size);

#endif
