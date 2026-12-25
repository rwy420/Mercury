global execve_leave

execve_leave:
	xchg bx, bx

	mov rsp, rcx
	mov cr3, rdx

	push 0x1b
	push rsi
	push 0x202
	push 0x23
	push rdi
	iretq
