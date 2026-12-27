bits 32

MBALIGN		equ 1 << 0
MEMINFO		equ 1 << 1
VIDEO_MODE	equ 1 << 2
MBFLAGS		equ MBALIGN | MEMINFO | VIDEO_MODE
MAGIC		equ 0x1BADB002
CHECKSUM	equ -(MAGIC + MBFLAGS)

PADDR_MASK 	equ 0xfffffffffff000
P_PRESENT 	equ 1 << 0
P_WRITE 	equ 1 << 1

EFLAGS_CPUID 	equ 1 << 21

CPUID_EXT_FEAT 	equ 0x80000001
CPUID_LM 	equ 1 << 29

section .multiboot.data
align 4
	dd MAGIC
	dd MBFLAGS
	dd CHECKSUM
	dd 0
	dd 0
	dd 0
	dd 0
	dd 0
	dd 0
	dd 1024		; screen width
	dd 768		; screen height
	dd 32		; screen bpp

section .multiboot.text
extern entry64

global multiboot_magic
global multiboot_header

global gdt

global stack_top

global bootstrap_pml4t
global bootstrap_pdpt0
global bootstrap_pdt0
global bootstrap_pt0

global _start

_start:
	mov dword [multiboot_magic], eax
	mov dword [multiboot_header], ebx
	
	mov esp, stack_top

	; check cpuid support
	pushfd
	pop eax

	mov ecx, eax
	xor eax, EFLAGS_CPUID
	push eax

	popfd
	pushfd
	pop eax

	push ecx
	popfd

	xor eax, ecx
	je .halt

	; check long mode support
	mov eax, CPUID_EXT_FEAT
	cpuid
	test edx, CPUID_LM
	jz .halt

	mov eax, cr0
	and eax, 01111111111111111111111111111111b
	mov cr0, eax

	mov eax, bootstrap_pml4t
	mov cr3, eax
	
	; pml4t[0] = pdpt 
	mov edi, cr3
	mov eax, bootstrap_pdpt0
	or eax, P_PRESENT | P_WRITE 
	mov [edi], eax

	; pml4t[511] = pdpt 
	mov edi, bootstrap_pml4t
	add edi, (8 * 511)
	mov eax, bootstrap_pdpt0
	or eax, P_PRESENT | P_WRITE
	mov [edi], eax

	; pdpt[0] = pdt
	mov edi, bootstrap_pdpt0
	mov eax, bootstrap_pdt0
	or eax, P_PRESENT | P_WRITE
	mov [edi], eax

	; pdt[0] = pt0
	mov edi, bootstrap_pdt0
	mov eax, bootstrap_pt0
	or eax, P_PRESENT | P_WRITE
	mov [edi], eax

	mov edi, bootstrap_pt0
	mov ebx, P_PRESENT | P_WRITE
	mov ecx, 512

	call map_pt

	; pdt[1] = pt1
	mov edi, bootstrap_pdt0
	add edi, 8
	mov eax, bootstrap_pt1
	or eax, P_PRESENT | P_WRITE
	mov [edi], eax

	mov edi, bootstrap_pt1
	mov ebx, P_PRESENT | P_WRITE
	add ebx, 0x200000
	mov ecx, 512

	call map_pt

	; pdt[1] = pt2
	mov edi, bootstrap_pdt0
	add edi, 16
	mov eax, bootstrap_pt2
	or eax, P_PRESENT | P_WRITE
	mov [edi], eax

	mov edi, bootstrap_pt2
	mov ebx, P_PRESENT | P_WRITE
	add ebx, 0x400000
	mov ecx, 512

	call map_pt

	;pdpt[510] = pdt
	mov edi, bootstrap_pdpt0
	add edi, (8 * 510)
	mov eax, bootstrap_pdt0
	or eax, P_PRESENT | P_WRITE
	mov [edi], eax

	mov eax, cr4
	or eax, 1 << 5
	mov cr4, eax

	mov ecx, 0xC0000080
	rdmsr
	or eax, 1 << 8
	wrmsr

	mov eax, cr0
	or eax, 1 << 31
	mov cr0, eax

	lgdt [gdt_pointer]

	jmp 0x08:entry64 

.halt:
	hlt 
	jmp .halt

map_pt:
.set_entry
	mov dword [edi], ebx
	add ebx, 0x1000
	add edi, 8
	loop .set_entry
	ret

section .multiboot.bss
align 4096

paging:
bootstrap_pml4t: resb 4096
bootstrap_pdpt0: resb 4096
bootstrap_pdt0: resb 4096
bootstrap_pt:
bootstrap_pt0: resb 4096
bootstrap_pt1: resb 4096
bootstrap_pt2: resb 4096

align 16

multiboot_magic: resd 1
multiboot_header: resd 1

gdt:
gdt_null:
	dq 0
gdt_code:
	dq 0x00AF9A000000FFFF
gdt_data:
	dq 0x00CF92000000FFFF
gdt_user_data:
	dq 0x00AFF2000000FFFF
gdt_user_code:
	dq 0x00AFFA000000FFFF
gdt_tss0:
	dq 0
gdt_tss1:
	dq 0
gdt_end:
gdt_pointer:
	dw gdt_end - gdt - 1
	dq gdt

tss: resb 104

stack: resb 16384
stack_top:
