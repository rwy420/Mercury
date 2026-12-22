global execve_leave

execve_leave:
	cli
	mov ebx, [esp + 4]	; uint32_t entry
	mov ecx, [esp + 8]	; uint32_t esp
	mov eax, [esp + 12] ; uint32_t cr3
	mov esp, [esp + 16] ; uint32_t kstack_top
	;mov cr3, eax
	mov ax, 0x23
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax
	push 0x23
	;push ecx
	push 0x202
	push 0x1B
	;push ebx
	iret
