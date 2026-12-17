#include <ls.h>
#include <stdio.h>
#include <dirent.h>

static char buffer[sizeof(Mercury_DirEnt) * MAX_DIRENT_COUNT];

int main(int argc, char** argv)
{
	write(1, argv[0], 0);
	
	if(argc < 2) return -1;

	uint32_t dir = open(argv[1], 0);
	if(!dir) return -1;

	size_t count = getdents(dir, &buffer, MAX_DIRENT_COUNT); 

	for(int i = 0; i < count; i++)
	{
		write(1, "ENT\n", 0);
	}

	return 0;
}
