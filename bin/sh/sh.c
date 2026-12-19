#include <sh.h>
#include <stdio.h>
#include <types.h>
#include <unistd.h>
#include <wait.h>

int main()
{
	char command[MAX_COMMAND_LEN];
	char* argv[MAX_ARGS + 1];

	for(;;)
	{
		write(1, "# ", 2);
		size_t len = read(0, command, MAX_COMMAND_LEN - 1);

		if(len <= 0) continue;

		command[len] = '\0';
		if(command[len - 1] == '\n') command[--len] = '\0';

		int argc = 0;
		char* p = command;

		while(argc < MAX_ARGS)
		{
			while(*p == ' ' || *p == '\t') p++;

			if(*p == '\0') break;

			argv[argc++] = p;

			while(*p && *p != ' ' && *p != '\t') p++;

			if(*p == '\0') break;

			*p++ = '\0';
		}

		if(argc == 0) continue;

		argv[argc] = 0;

		pid_t child = fork();

		if(child == 0)
		{
			int err = execve(argv[0], argv, 0);
			
			write(1, "Could not execute '", 0);
			write(1, argv[0], 0);
			write(1, "'\n", 0);

			continue;	
			exit(1); // Only do exit here once wait4 works
		}

		if(child > 0) waitpid(child, 0, 0); 
	}

	return 0;
}
