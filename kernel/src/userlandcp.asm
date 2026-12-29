global userland_copy
global userland_copy_crit
global userland_strncpy
global userland_strncpy_crit
global userland_copy_stop
global smap_disable
global smap_enable

extern smap_supported

userland_copy:
	mov rcx, rdx
userland_copy_crit:
	call smap_enable
	rep movsb
	jmp userland_copy_stop

userland_strncpy:
	test rdx, rdx
	jz userland_copy_stop
	mov al, [rsi]
	call smap_enable
userland_strncpy_crit:
	mov [rdi], al
	inc rsi
	inc rdi
	dec rdx
	test al, al
	jz userland_copy_stop
	jmp userland_strncpy
userland_copy_stop:
	call smap_disable
	mov rax, rcx
	ret

smap_enable:
	cmp byte [smap_supported], 0
	je .done
	stac
.done:
	ret

smap_disable:
	cmp byte [smap_supported], 0
	je .done
	clac
.done:
	ret
