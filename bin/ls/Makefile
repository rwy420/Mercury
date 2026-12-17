GCCPARAMS = -m32 -I./ -I../../lib/libc -nostdlib -nostdinc -fno-stack-protector -ffreestanding -fpie
LDPARAMS = -m32 -pie -nostdlib -nostdinc -I../../lib/libc -fno-stack-protector -fno-builtin -nostartfiles -ffreestanding -Wl,--hash-style=sysv

ls.elf:
	mkdir -p build
	gcc $(GCCPARAMS) -c ls.c -o build/ls.o
	gcc $(LDPARAMS)  build/ls.o ../../lib/crt/crt.o ../../lib/libc/libc.so -o $@

clean:
	rm -rf build
	rm ls.elf
