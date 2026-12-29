CPUID_SMAP 	equ 1 << 20
CPUID_SMEP 	equ 1 << 7
CR4_SMAP 	equ 1 << 21
CR4_SMEP 	equ 1 << 20

extern kernel_rsp_top
extern handle_irq_128

global syscall_entry
global enable_syscalls
global smap_supported

enable_syscalls:
	; SMAP and SMEP
	mov eax, 7
	xor ecx, ecx
	cpuid
	test ebx, CPUID_SMAP
	jz .supervisor_mp_done
	mov byte [smap_supported], 1
	mov rax, cr4
	or rax, CR4_SMAP
	mov cr4, rax

	test ebx, CPUID_SMEP
	jz .supervisor_mp_done
	or rax, CR4_SMEP
	mov cr4, rax
.supervisor_mp_done:
	xor eax, eax
	mov ecx, 0xC0000080
	rdmsr
	or eax, 1
	wrmsr

	mov ecx, 0xC0000081
	xor eax, eax
	mov edx, 0x00100008
	wrmsr

	mov ecx, 0xC0000082
	lea rax, syscall_entry
	mov rdx, rax
	shr rdx, 32
	wrmsr

	mov ecx, 0xC0000084
	mov eax, 0x700
	xor edx, edx
	wrmsr

	ret

syscall_entry:
	mov [user_rsp_tmp], rsp
	mov rsp, [kernel_rsp_top]

	push 0x1b
	push [user_rsp_tmp]
	push r11
	push 0x23
	push rcx
	jmp handle_irq_128 
	ud2

section .bss
user_rsp_tmp:  resq 1
smap_supported: resb 1
