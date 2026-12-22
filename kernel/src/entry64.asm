section .multiboot.text

global entry64

extern kernel_init
extern multiboot_magic
extern multiboot_header

entry64:
	mov edi, [multiboot_header]
	mov esi, [multiboot_magic]
	call kernel_init

	cli

.halt:
	hlt 
	jmp .halt
