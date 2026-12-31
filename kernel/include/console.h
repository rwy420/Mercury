#ifndef __MERCURY__CONSOLE_H
#define __MERCURY__CONSOLE_H

#include <types.h>

typedef struct
{
	uint16_t ws_row;
	uint16_t ws_col;
	uint16_t ws_xpixel;
	uint16_t ws_ypixel;
} WinSize;

void console_input(char c);
void console_init();
int console_read(uint32_t dev, void* buffer, size_t size);
int console_write(uint32_t dev, void* buffer, size_t size);

int console_get_win_size(WinSize* buffer);

#endif
