OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

SECTIONS {
	. = 0x00100000;
	.multiboot.data : {
		*(.multiboot.data)
	}

	.multiboot.text : {
		*(.multiboot.text)
	}

	.multiboot.bss : {
		*(.multiboot.bss)
	}

	. += 0xffffffff80000000;

	ld_kernel_start = .;

	.text ALIGN(4096) : AT(ADDR(.text) - 0xffffffff80000000) {
		*(.text)
	}

	.data ALIGN (4096) : AT(ADDR(.data) - 0xffffffff80000000) {
		*(.data)
		*(.rodata*)
	}

	.bss ALIGN (4096) : AT(ADDR(.bss) - 0xffffffff80000000) {
		*(COMMON)
       		*(.bss*)
   	}

   	/DISCARD/ : {
		*(.eh_frame);
		*(.comment*);
	}

	ld_kernel_end = .; 
}

