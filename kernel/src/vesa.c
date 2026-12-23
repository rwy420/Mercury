#include <vm.h>
#include <vesa.h>
#include <psf1.h>
#include <string.h>
#include <memory/paging.h>
#include <printf.h>

extern VesaInfo g_vesa_info;
uint32_t* vesa_fb;
static uint16_t x = 0, y = 0;

int syscall_printf(VFSNode* node, void* buffer, uint32_t offset, size_t length)
{
	kprintf(buffer);
	return 0;
}

void vesa_init()
{
	vesa_fb = (uint32_t*) g_vesa_info.fb;
}

void vesa_put_pixel(int x, int y, uint32_t color)
{
	vesa_fb[y * g_vesa_info.fb_width + y] = color;
}

void vesa_putc(char c, int x, int y, uint32_t fg, uint32_t bg)
{
	uint8_t *glyph = ((uint8_t*)(&u_vga16_psf) + sizeof(PSF1Header)) + (c * 0xE);
	
	for (int row = 0; row < 0xE; row++)
	{
        uint8_t bits = glyph[row];

        for (int col = 0; col < 8; col++)
		{
            int pixel_x = x + col;
            int pixel_y = y + row;
            int index = pixel_y * g_vesa_info.fb_width + pixel_x;

            if (bits & (1 << (7 - col))) vesa_fb[index] = fg;
            else vesa_fb[index] = bg;
        }
    }
}

void vesa_putc_inc(char c)
{
	switch(c)
	{
		case '\n':
			y += 0xE;
			x = 0;
			dbg_putc('\n');
			break;

		case '\b':
			if(x >= 0x8)
			{
				dbg_putc('\b');
				x -= 0x8;
			}

			break;

		default:
			vesa_putc(c, x, y, COLOR_WHITE, COLOR_BLACK);
			dbg_putc(c);
			x += 0x8;
	}

	if(x >= g_vesa_info.fb_width - 0x10)
	{
		y += 0xE;
		x = 0;
	}

	if(y >= g_vesa_info.fb_height - 0x20)
	{
		vesa_clear();
	}
}

void vesa_clear()
{
	x = 0;
	y = 0;
	memset(vesa_fb, 0x0, g_vesa_info.fb_height * g_vesa_info.fb_width * 4);
}

void vesa_map(PML4T* pd)
{
	map_area(pd, g_vesa_info.fb, g_vesa_info.fb, ALIGN_UP((g_vesa_info.fb_height * g_vesa_info.fb_width) / PAGE_SIZE, PAGE_SIZE),
			P_PRESENT | P_RW);
}
