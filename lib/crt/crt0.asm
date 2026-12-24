section .text

global _start
extern main

_start:
	xor rbp, rbp
	mov rax, [rsp] ; int argc
	lea rbx, [rsp + 4] ; char** argv

	push rbx
	push rax
	call main

	; Exit syscall
	mov rbx, rax ; use return value from main as error code
	mov rax, 1 ; syscall 1 = exit
	int 0x80

	; Shouldn't get here
	ud2 ; ud2 will cause an invalid opcode exception which terminates the task and therefore is the final way out of a task in case the
		; syscall to exit failed somehow
