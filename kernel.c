#include "emblem.h"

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

static void show_emblem(void)
{
    const char *const blocks[] = {" ", "▄", "▀", "█"};
    serial_write("\033[38;2;190;255;0;48;2;0;0;0m");
    for (unsigned row = 0; row < emblem_height; row += 2) {
        for (unsigned column = 0; column < emblem_width; ++column) {
            unsigned shift = (unsigned)emblem_width - 1u - column;
            unsigned upper = (emblem_rows[row] >> shift) & 1u;
            unsigned lower = (emblem_rows[row + 1] >> shift) & 1u;
            serial_write(blocks[upper * 2 + lower]);
        }
        serial_write("\r\n");
    }
    serial_write("\033[0m\r\n");
}

static int same_command(const char *line, const char *command)
{
    while (*line && *line == *command) {
        ++line;
        ++command;
    }
    return *line == *command;
}

static void console(void)
{
    char line[64];
    unsigned length = 0;
    int after_cr = 0;
    serial_write("barghest> ");
    for (;;) {
        if (!(inb(serial + 5) & 1u)) {
            __asm__ volatile ("pause");
            continue;
        }
        unsigned char key = inb(serial);
        if (key == '\n' && after_cr) {
            after_cr = 0;
            continue;
        }
        after_cr = key == '\r';
        if (key == '\r' || key == '\n') {
            line[length] = 0;
            serial_write("\r\n");
            if (same_command(line, "help"))
                serial_write("Commands: help, about\r\n");
            else if (same_command(line, "about"))
                serial_write("Barghest Kernel / x86\r\n");
            else if (length)
                serial_write("Unknown command. Type help.\r\n");
            length = 0;
            serial_write("barghest> ");
        } else if (key == '\b' || key == 127) {
            if (length) {
                --length;
                serial_write("\b \b");
            }
        } else if (key >= 32 && key <= 126 && length < sizeof line - 1) {
            const char echo[] = {(char)key, 0};
            line[length++] = (char)key;
            serial_write(echo);
        }
    }
}

void kernel_main(unsigned int multiboot_magic)
{
    serial_init();
    if (multiboot_magic != 0x2badb002u) {
        serial_write("Barghest: unexpected boot protocol.\r\n");
        return;
    }
    serial_write("Barghest kernel booted.\r\n");
    show_emblem();
    console();
}
