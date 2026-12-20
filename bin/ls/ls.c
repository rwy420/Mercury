#include <ls.h>
#include <stdio.h>
#include <dirent.h>

static char buffer[1024];

int main(int argc, char** argv)
{
	if(argc < 2) return -1;

	uint32_t dir = open(argv[1], 0);
	if(!dir) return -1;

	size_t nread = getdents(dir, &buffer, MAX_DIRENT_COUNT); 
	size_t nparsed = 0;

	while(nparsed < nread)
	{
		Mercury_DirEnt* ent = (Mercury_DirEnt*) &buffer + nparsed;

		write(1, ent->name, 0);
		write(1, "   ", 0);

		nparsed += ent->dirent_size;
	}

	write(1, "\n", 0);
	
	close(dir);

	return 0;
}
