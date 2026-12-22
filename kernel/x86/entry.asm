bits 32

MBALIGN		equ 1 << 0
MEMINFO		equ 1 << 1
VIDEO_MODE	equ 1 << 2
MBFLAGS		equ MBALIGN | MEMINFO | VIDEO_MODE
MAGIC		equ 0x1BADB002
CHECKSUM	equ -(MAGIC + MBFLAGS)

PT_ADDR_MASK 	equ 0xfffffffffff000
PT_PRESENT 	equ 1 << 0
PT_WRITE 	equ 1 << 1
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

global _start

_start:
	mov dword [multiboot_magic], eax
	mov dword [multiboot_header], ebx
	
	mov esp, stack_top

	mov eax, cr0
	and eax, 01111111111111111111111111111111b
	mov cr0, eax

	mov edi, pml4t
	mov cr3, edi
	xor eax, eax
	mov ecx, 0x1000
	rep stosd

	; pml4t[0] = pdpt 
	mov edi, cr3
	mov eax, pdpt
	or eax, 0x3
	mov [edi], eax

	; pml4t[511] = pdpt 
	mov edi, pml4t
	add edi, (8 * 511)
	mov eax, pdpt
	or eax, 0x3
	mov [edi], eax

	; pdpt[0] = pdt
	mov edi, pdpt
	mov eax, pdt
	or eax, 0x3
	mov [edi], eax

	; pdt[0] = pt
	mov edi, pdt
	mov eax, pt
	or eax, 0x3
	mov [edi], eax

	mov edi, pt
	mov ebx, 0x3
	mov ecx, 512

	call map_pt ; identity map first 2mb

	; pdpt[510] = pdt
	mov edi, pdpt
	add edi, (8 * 510)
	mov eax, pdt
	or eax, 0x3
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
pml4t: resb 4096
pdpt: resb 4096
pdt: resb 4096
pt: resb 4096

align 16

stack: resb 16384
stack_top:

multiboot_magic: resd 1
multiboot_header: resd 1

gdt:
gdt_null:
	dq 0
gdt_code:
	dd 0xFFFF
	db 0
	db 1 << 7 | 1 << 4 | 1 << 3 | 1 << 1
	db 1 << 7 | 1 << 5 | 0xF
	db 0
gdt_data:
	dd 0xFFFF
	db 0
	db 1 << 7 | 1 << 4 | 1 << 1
	db 1 << 7 | 1 << 6 | 0xF
	db 0
gdt_tss:
	dd 0x00000068
	dd 0x00CF8900
gdt_end:
gdt_pointer:
	dw gdt_end - gdt - 1
	dq gdt
