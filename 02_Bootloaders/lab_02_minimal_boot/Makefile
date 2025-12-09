CROSS_COMPILE ?= aarch64-linux-gnu-

all: kernel.elf

kernel.elf: boot.o linker.ld
	$(CROSS_COMPILE)ld -T linker.ld boot.o -o kernel.elf

boot.o: boot.s
	$(CROSS_COMPILE)as -g boot.s -o boot.o

run: kernel.elf
	qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel kernel.elf

clean:
	rm -f *.o *.elf
