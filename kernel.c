enum { serial = 0x3f8 };

static void outb(unsigned short port, unsigned char value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static unsigned char inb(unsigned short port)
{
    unsigned char value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void)
{
    outb(serial + 1, 0x00); /* Disable UART interrupts. */
    outb(serial + 3, 0x80); /* Access the baud divisor. */
    outb(serial + 0, 0x01);
    outb(serial + 1, 0x00);
    outb(serial + 3, 0x03); /* 8 data bits, no parity, one stop bit. */
    outb(serial + 2, 0xc7);
}

static void serial_write(const char *message)
{
    while (*message) {
        unsigned attempts = 100000;
        while (!(inb(serial + 5) & 0x20)) {
            if (--attempts == 0)
                return;
        }
        outb(serial, (unsigned char)*message++);
    }
}

void kernel_main(unsigned int multiboot_magic)
{
    serial_init();
    if (multiboot_magic == 0x2badb002u)
        serial_write("Barghest kernel booted.\r\n");
    else
        serial_write("Barghest: unexpected boot protocol.\r\n");
}
