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
Use a UTF-8 terminal with ANSI true-color support. Available commands:

- `uptime` shows elapsed seconds using interrupts from the PIT.
- `trap` deliberately triggers a breakpoint and returns to the console.
- `meminfo` shows free 4 KiB physical pages below 4 GiB.
- `memtest` allocates, checks and releases one physical page.
- `vmtest` verifies two virtual aliases of one physical page and releases it.
- `userdemo` runs a built-in ring 3 program that writes to the console and exits.
- `userfault` and `userwrite` check that ring 3 cannot read or write a kernel page.
- `help` and `about` show console and kernel information.

The physical allocator uses the Multiboot memory map. Paging protects the
kernel code and read-only data from writes and leaves address zero unmapped.
The console runs in supervisor mode. Built-in user programs have a separate
stack, a read-only code page, and a minimal `int 0x80` interface for write and
exit. This prototype runs one built-in user program at a time.
Press Ctrl+C to exit QEMU.
`make` alone builds `build/barghest.elf`.
