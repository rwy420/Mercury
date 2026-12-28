global userland_copy
global userland_copy_crit
global userland_strncpy
global userland_strncpy_crit
global userland_copy_stop

userland_copy:
	mov rcx, rdx
userland_copy_crit:
	rep movsb
	jmp userland_copy_stop

userland_strncpy:
	test rdx, rdx
	jz userland_copy_stop
	mov al, [rsi]
userland_strncpy_crit:
	mov [rdi], al
	inc rsi
	inc rdi
	dec rdx
	test al, al
	jz userland_copy_stop
	jmp userland_strncpy
userland_copy_stop:
	mov rax, rcx
	ret
