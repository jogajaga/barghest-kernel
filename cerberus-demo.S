.section .text
.code32
image:
    .ascii "BGX1"
    sub $128, %esp
    mov $3, %eax
    mov $(0x800000 + public_path - image), %ebx
    mov $(public_end - public_path), %ecx
    mov %esp, %edx
    mov $128, %esi
    int $0x80
    test %eax, %eax
    jle failed
    mov %eax, %ecx
    mov %esp, %ebx
    mov $1, %eax
    int $0x80
    mov $3, %eax
    mov $(0x800000 + private_path - image), %ebx
    mov $(private_end - private_path), %ecx
    mov %esp, %edx
    mov $128, %esi
    int $0x80
    cmp $-13, %eax
    jne failed
    mov $(0x800000 + passed - image), %ebx
    mov $(passed_end - passed), %ecx
    jmp print
failed:
    mov $(0x800000 + failure - image), %ebx
    mov $(failure_end - failure), %ecx
print:
    mov $1, %eax
    int $0x80
    mov $2, %eax
    int $0x80
    ud2
public_path: .ascii "/docs/welcome"
public_end:
private_path: .ascii "/etc/protected"
private_end:
passed: .ascii "Cerberus denied protected read; program continued.\r\n"
passed_end:
failure: .ascii "Cerberus demo failed.\r\n"
failure_end:
.section .note.GNU-stack, "", @progbits
