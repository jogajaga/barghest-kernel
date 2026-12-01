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
    lgdt gdt_pointer
    ljmp $0x08, $flat_segments
flat_segments:
    mov $0x10, %cx
    mov %cx, %ds
    mov %cx, %es
    mov %cx, %fs
    mov %cx, %gs
    mov %cx, %ss
    mov $stack_top, %esp
    xor %ebp, %ebp
    sub $8, %esp
    push %ebx
    push %eax
    call kernel_main
1:
    hlt
    jmp 1b
.size _start, . - _start


/* Normalize exception frames to vector, error code, EIP, CS, EFLAGS. */
.macro interrupt_stub vector
interrupt_\vector:
    .if !(\vector == 8 || (\vector >= 10 && \vector <= 14) || \vector == 17 || \vector == 21 || \vector == 29 || \vector == 30)
        push $0
    .endif
    push $\vector
    jmp interrupt_common
.endm

.irp vector,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32
    interrupt_stub \vector
.endr

interrupt_stub 128

interrupt_common:
    pushal
    cld
    mov %esp, %ebx
    and $-16, %esp
    sub $12, %esp
    push %ebx
    call interrupt_dispatch
    test %eax, %eax
    jnz user_return
    mov %ebx, %esp
    popal
    add $8, %esp
    iret


.global enter_user
enter_user:
    pushfl
    cli
    pushal
    mov %esp, user_resume_stack
    mov 40(%esp), %eax
    mov 44(%esp), %edx
    mov $0x23, %cx
    mov %cx, %ds
    mov %cx, %es
    push $0x23
    push %edx
    push $0x202
    push $0x1b
    push %eax
    iret

user_return:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov user_resume_stack, %esp
    popal
    popfl
    ret

.section .bss, "aw", @nobits
.align 4
user_resume_stack:
    .skip 4

.section .user_demo, "ax"
.global user_demo_start, user_demo_fault, user_demo_write_fault
user_demo_start:
    mov $1, %eax
    mov $(0x800000 + user_message - user_demo_start), %ebx
    mov $(user_message_end - user_message), %ecx
    int $0x80
    mov $2, %eax
    int $0x80
    ud2
user_demo_fault:
    /* Read a present, supervisor-only page in this kernel. */
    mov 0x100000, %eax
    ud2
user_demo_write_fault:
    movl $0, 0x100000
    ud2
user_message:
    .ascii "Hello from ring 3!\r\n"
user_message_end:

.section .rodata, "a"
.section .data, "aw"
.align 8
gdt:
    .quad 0
    .quad 0x00cf9b000000ffff
    .quad 0x00cf93000000ffff
    .quad 0x00cffb000000ffff
    .quad 0x00cff3000000ffff
.global tss_descriptor
tss_descriptor:
    .quad 0
gdt_pointer:
    .word gdt_pointer - gdt - 1
    .long gdt

.section .rodata, "a"
.align 4
.global syscall_stub
syscall_stub:
    .long interrupt_128
.global interrupt_stubs
interrupt_stubs:
.irp vector,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32
    .long interrupt_\vector
.endr

.section .note.GNU-stack, "", @progbits
