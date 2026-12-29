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
	mov rcx, rdx ; so it matches reb movsb since they use the same return code
.loop:
	test rcx, rcx
	jz userland_copy_stop
	call smap_set_ac
	mov al, [rsi]
userland_strncpy_crit:
	mov [rdi], al
	inc rsi
	inc rdi
	dec rcx
	test al, al
	jz userland_copy_stop
	jmp userland_strncpy.loop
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
