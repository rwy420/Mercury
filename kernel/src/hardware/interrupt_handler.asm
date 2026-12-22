extern interrupt_handler

%macro exception_interrupt_noerr 1
global handle_irq_%1
handle_irq_%1:
	;mov dword [interrupt_number], %1
	;push dword 0 ; error code placeholder
	jmp common_interrupt_handler
%endmacro

%macro exception_interrupt 1
global handle_irq_%1
handle_irq_%1:
	;mov dword [interrupt_number], %1	
	jmp common_interrupt_handler
%endmacro

%macro interrupt 1
global handle_irq_%1
handle_irq_%1:
	;mov dword [interrupt_number], %1
	;push dword 0
	jmp common_interrupt_handler
%endmacro

common_interrupt_handler:
	;push ebp
	;push edi
	;push esi
	;push edx
	;push ecx
	;push ebx
	;push eax

	;mov ax, 0x10
	;mov ds, ax
	;mov es, ax
	;mov fs, ax
	;mov gs, ax

	;push esp ; CPUState*
	;push dword [interrupt_number]

	;cld
	;call interrupt_handler
	;mov esp, eax

	;pop eax
	;pop ebx
	;pop ecx
	;pop edx
	;pop esi
	;pop edi
	;pop ebp

	;add esp, 4 ; make up for the error code

	iret

exception_interrupt_noerr	00	; Division Error
exception_interrupt_noerr	01	; Debug
exception_interrupt_noerr	02	; Non Maskable Interrupt
exception_interrupt_noerr	03	; Breakpoint
exception_interrupt_noerr	04	; Overflow
exception_interrupt_noerr	05	; Bound Range Exceeded
exception_interrupt_noerr	06	; Invalid Opcode
exception_interrupt_noerr	07	; Device Not Available
exception_interrupt			08  ; Double Fault
exception_interrupt			10  ; Invalid TSS
exception_interrupt			11	; Segment Not Present
exception_interrupt			12	; Stack Segment Fault
exception_interrupt			13	; General Protection Fault
exception_interrupt			14	; Page Fault	
exception_interrupt_noerr	16	; x87 Floating Point Exception
exception_interrupt			17	; Alignment Check
exception_interrupt_noerr	18	; Machine Check
exception_interrupt_noerr	19	; SIMD Floating Point Exception
exception_interrupt_noerr	20	; Virtualization Exception
exception_interrupt			21	; Control Protection Exception
exception_interrupt_noerr	28	; Hypervisor Injection Exception
exception_interrupt			29	; VMM Communication Exception
exception_interrupt			30	; Security Exception

interrupt 32					; PIT
interrupt 33					; Keyboard
interrupt 128					; Syscall
interrupt 129					; Yield

section .data
interrupt_number dd 0
