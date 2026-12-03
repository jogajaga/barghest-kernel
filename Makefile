CC = gcc
LD = ld
OBJCOPY = objcopy
QEMU = qemu-system-i386
CFLAGS = -m32 -std=c17 -O2 -Wall -Wextra -Werror -ffreestanding -fno-pie -fno-stack-protector

.PHONY: all run clean
all: build/barghest.elf build/bootfs.bgf

build:
	mkdir -p $@

build/boot.o: boot.S | build
	$(CC) -m32 -c $< -o $@

build/kernel.o: kernel.c emblem.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/barghest.elf: build/boot.o build/kernel.o linker.ld
	$(LD) -m elf_i386 -T linker.ld -o $@ build/boot.o build/kernel.o

build/%.o: %.S | build
	$(CC) -m32 -c $< -o $@

build/%.bgx: build/%.o
	$(OBJCOPY) -O binary -j .text $< $@

build/bootfs.bgf: build/hello.bgx build/about.bgx build/cerberus-demo.bgx mkbootfs.py
	python3 mkbootfs.py $(filter %.bgx,$^) $@

PROGRAM ?= build/bootfs.bgf
run: build/barghest.elf $(PROGRAM)
	$(QEMU) -display none -monitor none -serial stdio -no-reboot -kernel $< $(if $(PROGRAM),-initrd $(PROGRAM))

clean:
	rm -rf build
