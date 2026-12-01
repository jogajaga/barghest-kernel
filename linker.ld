ENTRY(_start)

SECTIONS {
    . = 1M;
    kernel_start = .;
    .multiboot : { KEEP(*(.multiboot)) }
    .text ALIGN(4K) : { *(.text .text.*) }
    .rodata ALIGN(4K) : { *(.rodata .rodata.*) }
    .user_demo ALIGN(4K) : { KEEP(*(.user_demo)) }
    ASSERT(SIZEOF(.user_demo) <= 4K, "User demo exceeds one page")
    kernel_writable_start = ALIGN(4K);
    .data ALIGN(4K) : { *(.data .data.*) }
    .bss ALIGN(4K) : { *(COMMON) *(.bss .bss.*) }
    kernel_end = ALIGN(4K);
    ASSERT(kernel_end <= 4M, "Kernel exceeds its bootstrap page table")
}
