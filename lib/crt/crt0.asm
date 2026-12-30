section .text

global _start
extern main

_start:
	xor rbp, rbp
	xor rdi, rdi

	xchg bx, bx

	mov edi, [rsp] ; int argc
	lea rsi, [rsp + 8] ; char** argv
	call main

	; Exit
	mov rdi, rax
	mov rax, 0x3C
	int 0x80

	ud2
