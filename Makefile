CC = gcc
LD = ld
OBJCOPY = objcopy
QEMU = qemu-system-i386
CFLAGS = -m32 -std=c17 -O2 -Wall -Wextra -Werror -ffreestanding -fno-pie -fno-stack-protector

.PHONY: all run clean
all: build/barghest.elf build/hello.bgx

build:
	mkdir -p $@

build/boot.o: boot.S | build
	$(CC) -m32 -c $< -o $@

build/kernel.o: kernel.c emblem.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/barghest.elf: build/boot.o build/kernel.o linker.ld
	$(LD) -m elf_i386 -T linker.ld -o $@ build/boot.o build/kernel.o

build/hello.o: hello.S | build
	$(CC) -m32 -c $< -o $@

build/hello.bgx: build/hello.o
	$(OBJCOPY) -O binary -j .text $< $@

PROGRAM ?= build/hello.bgx
run: build/barghest.elf $(PROGRAM)
	$(QEMU) -display none -monitor none -serial stdio -no-reboot -kernel $< $(if $(PROGRAM),-initrd $(PROGRAM))

clean:
	rm -rf build
