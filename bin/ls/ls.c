#include <ls.h>
#include <stdio.h>
#include <dirent.h>
#include <string.h>

static char buffer[1024];

int main(int argc, char** argv)
{
	if(argc < 2) return -1;

	int dir = open(argv[1], 0);
	if(dir < 0)
	{
		write(1, "Could not open '", 17);
		write(1, argv[1], strlen(argv[1]) + 1);
		write(1, "'\n", 3);
		return  dir;
	}

	ssize_t nread = getdents(dir, &buffer, sizeof(buffer)); 
	if(nread < 0) return nread;
	
	size_t nparsed = 0;

	while(nparsed < nread)
	{
		Mercury_DirEnt* ent = (Mercury_DirEnt*) (buffer + nparsed);

		write(1, ent->name, strlen(ent->name) + 1);
		write(1, "   ", 4);

		nparsed += ent->dirent_size;
	}

	write(1, "\n", 2);
	
	close(dir);

	return 0;
}
