IMG := kernel.img
MNT := mnt
SIZE := 512M

KERNEL := kernel/kernel.elf
GRUBCFG := grub/grub.cfg

clean:
	cd kernel && make clean

kernel.elf:
	cd kernel && make kernel.elf

libc.so:
	cd lib/libc && make libc.so

grub: kernel.elf
	./makeimg.sh
	
rebuild: kernel.elf
	@echo "Mounting and copying new kernel..."
	LOOP=$$(sudo losetup --find --partscan --show $(IMG)); \
	PART=$${LOOP}p1; \
	mkdir -p $(MNT); \
	sudo mount $${PART} $(MNT); \
	sudo cp $(KERNEL) $(MNT)/boot/kernel.elf; \
	sync; \
	sudo umount $(MNT); \
	sudo losetup -d $${LOOP}; \
	echo "Kernel updated in $(IMG)"

qemu-usb:
	qemu-system-x86_64 -enable-kvm -cpu host -device qemu-xhci -device usb-storage,drive=disk -drive file=kernel.img,if=none,id=disk,format=raw -device rtl8139,netdev=net0 -netdev user,id=net0 -m 2048M -debugcon stdio

qemu:
	qemu-system-x86_64 -smp 4 -cpu qemu64,+smap,+smep -drive file=kernel.img,if=ide,format=raw -device rtl8139,netdev=net0 -netdev user,id=net0 -m 2048M -debugcon stdio \
		-d int,cpu_reset -no-reboot -no-shutdown -D qemu.log

qemu-nosmap:
	qemu-system-x86_64 -smp 4 -drive file=kernel.img,if=ide,format=raw -device rtl8139,netdev=net0 -netdev user,id=net0 -m 2048M -debugcon stdio -d int,cpu_reset \
		-no-reboot -no-shutdown -D qemu.log

qemu-gdb:
	qemu-system-x86_64 -drive file=kernel.img,if=ide,format=raw -device rtl8139,netdev=net0 -netdev user,id=net0 -m 2048M -debugcon stdio -d int,cpu_reset \
		-no-reboot -no-shutdown -D qemu.log -s -S

qemu-kvm:
	qemu-system-x86_64 -enable-kvm -cpu host -drive file=kernel.img,if=ide,format=raw -device rtl8139,netdev=net0 -netdev user,id=net0 -m 2048M


bochs:
	bochs -debugger -f bochs_config
