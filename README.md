
# Mercury

Mercury is a WIP x86-32 kernel.

## Showcase
Here, you can see the program at `/bin/ls` being executed by the shell (`/bin/sh`, `execve`'d by the kernel) to list the `/dev` directory. Programs are executed in usermode and they can use syscall wrappers like `execve`, `waitpid` or `read` from Mercury's `libc.so`. 

![showcase](https://raw.githubusercontent.com/rwy420/Mercury/refs/heads/master/doc/2026-12-19-235959_hyprshot.png) 
