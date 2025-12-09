CROSS_COMPILE ?= aarch64-linux-gnu-

all: loader.elf payload.bin

loader.elf: loader.s
	$(CROSS_COMPILE)as -g loader.s -o loader.o
	$(CROSS_COMPILE)ld -Ttext 0x40000000 loader.o -o loader.elf

payload.bin: payload.s
	$(CROSS_COMPILE)as -g payload.s -o payload.o
	$(CROSS_COMPILE)ld -Ttext 0x40100000 payload.o -o payload.elf
	$(CROSS_COMPILE)objcopy -O binary payload.elf payload.bin

run: loader.elf payload.bin
	# Load loader.elf as kernel
	# Load payload.bin at 0x40100000 using generic-loader device
	qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic \
		-kernel loader.elf \
		-device loader,file=payload.bin,addr=0x40100000,force-raw=on

clean:
	rm -f *.o *.elf *.bin
