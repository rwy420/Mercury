global userland_copy
global userland_copy_crit
global userland_strncpy
global userland_strncpy_crit
global userland_copy_stop
global smap_set_ac
global smap_clear_ac

extern smap_supported

userland_copy:
	mov rcx, rdx
userland_copy_crit:
	call smap_set_ac
	rep movsb
	jmp userland_copy_stop

userland_strncpy:
	test rdx, rdx
	jz userland_copy_stop
	mov al, [rsi]
	call smap_set_ac
userland_strncpy_crit:
	mov [rdi], al
	inc rsi
	inc rdi
	dec rdx
	test al, al
	jz userland_copy_stop
	jmp userland_strncpy
userland_copy_stop:
	call smap_clear_ac
	mov rax, rcx
	ret

smap_set_ac:
	cmp byte [smap_supported], 0
	je .done
	stac
.done:
	ret

smap_clear_ac:
	cmp byte [smap_supported], 0
	je .done
	clac
.done:
	ret
