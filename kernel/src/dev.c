#include <dev.h>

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
