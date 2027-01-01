GCCPARAMS = -m64 -Iinclude -nostdlib -fno-builtin -fno-exceptions -fno-omit-frame-pointer -fno-pic \
			-fno-leading-underscore -fno-stack-protector -Wwrite-strings -mno-red-zone -mcmodel=kernel \
			-O2 -mgeneral-regs-only -ffunction-sections -mfpmath=sse -fdata-sections -finline-small-functions -fstrict-volatile-bitfields

NASMPARAMS = -felf64
LDPARAMS = -melf_x86_64

SRC_DIRS := x86 src src/common src/exec/elf64 src/exec src/fs src/fs/devfs src/fs/vfs src/fs/ustar src/fs/fat src/fs/fat32 src/hardware src/memory \
			src/net src/driver src/driver/ata src/driver/ps2 src/driver/sata src/driver/vga src/acpi
BUILD_DIR := build

C_SOURCES := $(wildcard $(addsuffix /*.c, $(SRC_DIRS)))
ASM_SOURCES := $(wildcard $(addsuffix /*.asm, $(SRC_DIRS)))

C_OBJECTS := $(patsubst %.c, $(BUILD_DIR)/%.o, $(C_SOURCES))
ASM_OBJECTS := $(patsubst %.asm, $(BUILD_DIR)/%.o, $(ASM_SOURCES))
OBJECTS := $(ASM_OBJECTS) $(ASM_OBJECTS32) $(C_OBJECTS)

$(BUILD_DIR)/%.o: %.asm
	@mkdir -p $(dir $@)
	nasm $(NASMPARAMS) -o $@ $< 

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	gcc $(GCCPARAMS) -c $< -o $@

kernel.elf: linker.ld $(OBJECTS)
	ld $(LDPARAMS) -T $< -o $@ $(OBJECTS)
	#strip --strip-all kernel.elf

clean:
	rm -rf ./build
	rm kernel.elf
