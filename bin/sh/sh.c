#include <sh.h>
#include <stdio.h>
#include <types.h>
#include <unistd.h>
#include <wait.h>
#include <string.h>

int main()
{
	char command[MAX_COMMAND_LEN];
	char* argv[MAX_ARGS + 1];

	for(;;)
	{
		write(1, "# ", 3);
		ssize_t len = read(0, command, MAX_COMMAND_LEN - 1);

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
			
			write(1, "Could not execute '", 20);
			write(1, argv[0], strlen(argv[0]) + 1);
			write(1, "'\n", 3);

			exit(err);
		}

		if(child > 0)
		{
			int exit_status;
			wait4(child, &exit_status, 0, 0);
		}
	}

	return 0;
}
