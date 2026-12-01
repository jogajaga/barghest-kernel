/* Flat Multiboot program image. The kernel maps it at 0x00800000. */
.section .text
.code32
image:
    .ascii "BGX1"
entry:
    mov $1, %eax
    mov $(0x800000 + message - image), %ebx
    mov $(message_end - message), %ecx
    int $0x80
    mov $2, %eax
    int $0x80
    ud2
message:
    .ascii "Hello from a separate Barghest program!\r\n"
message_end:
.section .note.GNU-stack, "", @progbits
