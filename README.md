# Barghest Kernel

Barghest is a freestanding x86 kernel written in C and GNU assembly. This first
version boots through Multiboot v1, sets up a stack, and starts an interactive serial console on COM1.
It is a separate project from the Barghest security dashboard.

## Build and run

Install GCC with x86 32-bit code generation, GNU binutils, Make and
`qemu-system-i386`. The kernel uses no host C library.

```sh
make run
```

The terminal displays the acid-green Barghest emblem and the `barghest>` prompt.
Use a UTF-8 terminal with ANSI true-color support. Type `help` or `about`.
Press Ctrl+C to exit QEMU.
`make` alone builds `build/barghest.elf`.
