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
- `help` and `about` show console and kernel information.

The physical allocator uses the Multiboot memory map. Paging protects the
kernel code and read-only data from writes and leaves address zero unmapped.
The current console still runs in supervisor mode.
Press Ctrl+C to exit QEMU.
`make` alone builds `build/barghest.elf`.
