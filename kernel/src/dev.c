#include <dev.h>
#include <vm.h>
#include <errno.h>
#include <console.h>
#include <string.h>
#include <user.h>

Device* g_devices[MAX_DEV_NUM];
int g_device_num;
int drive_num;

int device_register(Device *device)
{
	if(!device) return -1;
	if(g_device_num > MAX_DEV_NUM - 1) return -1;

	g_devices[g_device_num++] = device;

	return 0;
}

void gen_drive_name(char* name)
{
	name[0] = 's';
	name[1] = 'd';
	name[2] = 'a' + drive_num++;
	name[3] = '\0';
}

int syscall_ioctl(CPUState* cpu)
{
	uint32_t fd = cpu->rdi;
	uint32_t cmd = cpu->rsi;
	uint64_t arg = cpu->rdx;

	int err = -ENOTTY;

	switch(cmd)
	{
		case TIOCGWINSZ:
			WinSize buffer;
			memset(&buffer, 0, sizeof(WinSize));

			err = console_get_win_size(&buffer);
			if(err) break;

			copy_to_user((void*) arg, &buffer, sizeof(WinSize));
			break;

		default:
			dbgprintf("syscall_ioctl: %x\n", cmd);
	}

	return err;
}
