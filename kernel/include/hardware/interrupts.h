#ifndef __MERCURY__HARDWARE__INTERRUPTS_H
#define __MERCURY__HARDWARE__INTERRUPTS_H

#include <hardware/pic.h>
#include <types.h>
#include <memory/gdt.h>
#include <hardware/port.h>

typedef struct
{
	uint16_t limit;
	uint64_t base;
} __attribute__((packed)) IDT;

typedef struct
{
	uint16_t isr_low;
	uint16_t kernel_cs;
	uint8_t ist;
	uint8_t attributes;
	uint16_t isr_mid;
	uint32_t isr_high;
	uint32_t reserved;
} __attribute__((packed)) IDTDescriptor;

void install_idt();

void handle_irq_00();
void handle_irq_01();
void handle_irq_02();
void handle_irq_03();
void handle_irq_04();
void handle_irq_05();
void handle_irq_06();
void handle_irq_07();
void handle_irq_08();
void handle_irq_10();
void handle_irq_11();
void handle_irq_12();
void handle_irq_13();
void handle_irq_14();
void handle_irq_16();
void handle_irq_17();
void handle_irq_18();
void handle_irq_19();
void handle_irq_20();
void handle_irq_21();
void handle_irq_28();
void handle_irq_29();
void handle_irq_30();
void handle_irq_31();

void handle_irq_32();
void handle_irq_33();
void handle_irq_128();
void handle_irq_129();

typedef struct
{
	uint64_t r15;
	uint64_t r14;
	uint64_t r13;
	uint64_t r12;
	uint64_t r11;
	uint64_t r10;
	uint64_t r9;
	uint64_t r8;
	uint64_t rdi;
	uint64_t rsi;
	uint64_t rbp;
	uint64_t rbx;
	uint64_t rdx;
	uint64_t rcx;
    	uint64_t rax;

	uint64_t interrupt;
	uint64_t error_code;
	uint64_t rip;
	uint64_t cs;
	uint64_t eflags;
	uint64_t rsp;
	uint64_t ss;
} __attribute__((packed)) CPUState;

typedef void (*isr_t)(CPUState* cpu);

void register_interrupt_handler(uint8_t n, isr_t handler);
uint64_t interrupt_handler(uint64_t rsp);

#endif 
