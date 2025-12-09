CROSS_COMPILE ?= aarch64-linux-gnu-

all: kernel.elf

kernel.elf: start.o uart.o linker.ld
	$(CROSS_COMPILE)ld -T linker.ld start.o uart.o -o kernel.elf

start.o: start.s
	$(CROSS_COMPILE)as -g start.s -o start.o

uart.o: uart.c
	$(CROSS_COMPILE)gcc -g -c uart.c -o uart.o

linker.ld:
	echo "ENTRY(_start) SECTIONS { . = 0x40000000; .text : { *(.text) } .data : { *(.data) } .bss : { *(.bss) } }" > linker.ld

run: kernel.elf
	qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel kernel.elf

clean:
	rm -f *.o *.elf linker.ld
