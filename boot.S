/* Multiboot v1 header consumed by the loader. */
.section .multiboot, "a"
.align 4
.long 0x1badb002
.long 0
.long -0x1badb002

.section .bss, "aw", @nobits
.align 16
stack_bottom:
.skip 16384
stack_top:

.section .text, "ax"
.code32
.global _start
.type _start, @function
_start:
    cli
    cld
    mov $stack_top, %esp
    xor %ebp, %ebp
    sub $12, %esp
    push %eax
    call kernel_main
1:
    hlt
    jmp 1b
.size _start, . - _start

.section .note.GNU-stack, "", @progbits
