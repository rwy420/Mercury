section .multiboot.text

global entry64

extern kernel_init
extern multiboot_magic
extern multiboot_header

entry64:
	add rsp, 0xFFFFFFFF80000000

	mov ax, 0x10
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax
	mov ss, ax

	mov edi, [multiboot_header]
	mov esi, [multiboot_magic]
	call kernel_init

	cli

.halt:
	hlt 
	jmp .halt
