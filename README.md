# Barghest Kernel

Barghest is a freestanding x86 kernel written in C and GNU assembly. This first
version boots through Multiboot v1, sets up a stack, writes to COM1, and halts.
It is a separate project from the Barghest security dashboard.

## Build and run

Install GCC with x86 32-bit code generation, GNU binutils, Make and
`qemu-system-i386`. The kernel uses no host C library.

```sh
make run
```

Expected output: `Barghest kernel booted.` Press Ctrl+C to exit QEMU.
`make` alone builds `build/barghest.elf`.
