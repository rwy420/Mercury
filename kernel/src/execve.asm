global execve_leave

; void execve_leave(uint64_t entry, uint64_t esp, uint64_t cr3, uint64_t kstack_top); 
execve_leave:
	xchg bx, bx

	mov rsp, rcx
	mov cr3, rdx
	;mov ax, 0x18
	;mov ds, ax
	;mov es, ax
	;mov fs, ax
	;mov gs, ax
	push 0x1b
	push rsi
	push 0x202
	push 0x23
	push rdi
	iretq
