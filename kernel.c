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

static void serial_number(unsigned value, unsigned base)
{
    const char digits[] = "0123456789abcdef";
    char text[12];
    unsigned position = sizeof text - 1;
    text[position] = 0;
    do {
        text[--position] = digits[value % base];
        value /= base;
    } while (value);
    serial_write(text + position);
}

struct idt_gate {
    unsigned short low, selector;
    unsigned char zero, flags;
    unsigned short high;
} __attribute__((packed));

struct idt_pointer {
    unsigned short limit;
    unsigned address;
} __attribute__((packed));

enum { user_base = 0x800000, user_stack_top = user_base + 8192 };
extern const char user_demo_start[], user_demo_fault[], user_demo_write_fault[];
extern void enter_user(unsigned address, unsigned stack);
extern void (*const syscall_stub)(void);
extern unsigned tss_descriptor[2];
static unsigned tss[26];
static unsigned char interrupt_stack[8192] __attribute__((aligned(16)));

static void setup_task_state(void)
{
    unsigned base = (unsigned)tss;
    tss[1] = (unsigned)(interrupt_stack + sizeof interrupt_stack);
    tss[2] = 0x10;
    tss[25] = (unsigned)sizeof tss << 16;
    tss_descriptor[0] = (sizeof tss - 1) | (base << 16);
    tss_descriptor[1] = (base & 0xff000000u) | 0x8900u | ((base >> 16) & 0xffu);
    unsigned short selector = 0x28;
    __asm__ volatile ("ltr %0" : : "r"(selector) : "memory");
}

struct interrupt_frame {
    unsigned edi, esi, ebp, saved_esp, ebx, edx, ecx, eax;
    unsigned vector, error, instruction, cs;
};

extern void (*const interrupt_stubs[33])(void);
static struct idt_gate idt[256];
static volatile unsigned ticks;
static unsigned user_started;
enum { timer_hz = 100 };

int interrupt_dispatch(struct interrupt_frame *frame)
{
    if (frame->vector == 32) {
        ++ticks;
        outb(0x20, 0x20);
        if ((frame->cs & 3u) == 3u && ticks - user_started >= 2u * timer_hz) {
            serial_write("User program timed out.\r\n");
            return 1;
        }
        return 0;
    }
    int user = (frame->cs & 3u) == 3u;
    if (user && frame->vector == 128) {
        if (frame->eax == 2) {
            serial_write("User program exited.\r\n");
            return 1;
        }
        if (frame->eax == 1 && frame->ebx >= user_base && frame->ebx < user_base + 4096u &&
            frame->ecx <= 256u && frame->ecx <= user_base + 4096u - frame->ebx) {
            const char *buffer = (const void *)frame->ebx;
            for (unsigned i = 0; i < frame->ecx; ++i) {
                char byte[] = {buffer[i], 0};
                serial_write(byte);
            }
            frame->eax = frame->ecx;
        } else {
            frame->eax = ~0u;
        }
        return 0;
    }
    serial_write("CPU exception ");
    serial_number(frame->vector, 10);
    serial_write(" at EIP=0x");
    serial_number(frame->instruction, 16);
    serial_write(", error=0x");
    serial_number(frame->error, 16);
    if (frame->vector == 14) {
        unsigned address;
        __asm__ volatile ("mov %%cr2, %0" : "=r"(address));
        serial_write(", address=0x");
        serial_number(address, 16);
        serial_write(frame->error & 1 ? " protection violation" : " page not present");
        serial_write(frame->error & 2 ? ", write" : ", read");
        serial_write(frame->error & 4 ? ", user" : ", supervisor");
    }
    serial_write("\r\n");
    if (user) {
        serial_write("User program terminated.\r\n");
        return 1;
    }
    if (frame->vector != 3) {
        for (;;)
            __asm__ volatile ("cli; hlt");
    }
    return 0;
}

static void pic_write(unsigned short port, unsigned char value)
{
    outb(port, value);
    outb(0x80, 0);
}

static void interrupts_init(void)
{
    unsigned short cs;
    __asm__ volatile ("mov %%cs, %0" : "=r"(cs));
    for (unsigned i = 0; i < 33; ++i) {
        unsigned address = (unsigned)interrupt_stubs[i];
        idt[i] = (struct idt_gate){address, cs, 0, 0x8e, address >> 16};
    }
    unsigned syscall_address = (unsigned)syscall_stub;
    idt[128] = (struct idt_gate){syscall_address, cs, 0, 0xee, syscall_address >> 16};
    setup_task_state();
    struct idt_pointer pointer = {sizeof idt - 1, (unsigned)idt};
    __asm__ volatile ("lidt %0" : : "m"(pointer) : "memory");

    /* Remap the legacy PIC and mask all lines except PIT IRQ0. */
    pic_write(0x20, 0x11);
    pic_write(0xa0, 0x11);
    pic_write(0x21, 0x20);
    pic_write(0xa1, 0x28);
    pic_write(0x21, 4);
    pic_write(0xa1, 2);
    pic_write(0x21, 1);
    pic_write(0xa1, 1);
    pic_write(0x21, 0xfe);
    pic_write(0xa1, 0xff);
    unsigned divisor = 1193182 / timer_hz;
    outb(0x43, 0x34);
    outb(0x40, divisor & 0xff);
    outb(0x40, divisor >> 8);
    __asm__ volatile ("sti" : : : "memory");
}

enum { page_size = 4096, page_count = 1 << 20 };
static unsigned free_bitmap[page_count / 32];
static unsigned free_pages;
extern const char kernel_end[];

struct memory_region {
    unsigned size;
    unsigned long long base, length;
    unsigned type;
} __attribute__((packed));

static void map_pages(unsigned long long start, unsigned long long end, int available)
{
    const unsigned long long limit = 1ull << 32;
    if (start >= end || start >= limit)
        return;
    if (end > limit)
        end = limit;
    if (available)
        start += page_size - 1;
    else
        end += page_size - 1;
    for (unsigned i = (unsigned)(start >> 12); i < (unsigned)(end >> 12); ++i) {
        unsigned mask = 1u << (i % 32);
        if (available) {
            if (!(free_bitmap[i / 32] & mask))
                ++free_pages;
            free_bitmap[i / 32] |= mask;
        } else {
            if (free_bitmap[i / 32] & mask)
                --free_pages;
            free_bitmap[i / 32] &= ~mask;
        }
    }
}

static int memory_init(const unsigned *info)
{
    /* The loader-owned map is consumed before paging is enabled. */
    if (!(info[0] & (1u << 6)))
        return 0;
    unsigned size = info[11], address = info[12];
    if (!size || !address || size > ~0u - address)
        return 0;

    for (unsigned pass = 0; pass < 3; ++pass) {
        unsigned offset = 0;
        while (offset < size) {
            const struct memory_region *region = (const void *)(address + offset);
            if (size - offset < sizeof *region || region->size < 20 ||
                region->size > size - offset - 4)
                return 0;
            unsigned long long end = region->base + region->length;
            if (end < region->base)
                return 0;
            if ((pass == 1 && region->type == 1) || (pass == 2 && region->type != 1))
                map_pages(region->base, end, pass == 1);
            offset += region->size + 4;
        }
    }
    map_pages(0, (unsigned)kernel_end, 0);
    map_pages(address, (unsigned long long)address + size, 0);
    map_pages((unsigned)info, (unsigned long long)(unsigned)info + 52, 0);
    return 1;
}

static unsigned allocate_page(void)
{
    for (unsigned word = 0; word < page_count / 32; ++word) {
        if (free_bitmap[word]) {
            unsigned bit = __builtin_ctz(free_bitmap[word]);
            free_bitmap[word] &= ~(1u << bit);
            --free_pages;
            return (word * 32 + bit) * page_size;
        }
    }
    return 0;
}

enum {
    table_entries = 1024,
    page_present = 1u,
    page_writable = 2u,
    scratch_base = 1u << 22,
};

static unsigned page_directory[table_entries] __attribute__((aligned(page_size)));
static unsigned kernel_table[table_entries] __attribute__((aligned(page_size)));
static unsigned scratch_table[table_entries] __attribute__((aligned(page_size)));
static unsigned user_table[table_entries] __attribute__((aligned(page_size)));
static unsigned char user_stack[page_size] __attribute__((aligned(page_size)));

static unsigned char program_image[page_size] __attribute__((aligned(page_size)));
static unsigned program_size;
enum { program_header_size = 4, page_user = 4 };

static void load_program(const unsigned *info)
{
    if (!(info[0] & (1u << 3)) || !info[5])
        return;
    if (info[5] != 1 || !info[6] || (info[6] & 3u) || info[6] > ~0u - 15u) {
        serial_write("Expected one Multiboot program module.\r\n");
        return;
    }
    const unsigned *module = (const void *)info[6];
    unsigned start = module[0], end = module[1];
    if (!start || end <= start || end - start <= program_header_size || end - start > page_size) {
        serial_write("Invalid program module size.\r\n");
        return;
    }
    const unsigned char *image = (const void *)start;
    if (image[0] != 'B' || image[1] != 'G' || image[2] != 'X' || image[3] != '1') {
        serial_write("Unsupported program module format.\r\n");
        return;
    }
    program_size = end - start;
    for (unsigned i = 0; i < program_size; ++i)
        program_image[i] = image[i];
}

static void run_user_image(unsigned physical, unsigned offset)
{
    for (unsigned i = 0; i < sizeof user_stack; ++i)
        user_stack[i] = 0;
    user_table[0] = physical | page_present | page_user;
    __asm__ volatile ("invlpg (%0)" : : "r"(user_base) : "memory");
    user_started = ticks;
    enter_user(user_base + offset, user_stack_top);
    user_table[0] = 0;
    __asm__ volatile ("invlpg (%0)" : : "r"(user_base) : "memory");
}

static void run_user_demo(const char *entry)
{
    run_user_image((unsigned)user_demo_start, (unsigned)entry - (unsigned)user_demo_start);
}
extern const char kernel_start[], kernel_writable_start[];

static void paging_init(void)
{
    for (unsigned address = (unsigned)kernel_start; address < (unsigned)kernel_end; address += page_size) {
        unsigned flags = page_present;
        if (address >= (unsigned)kernel_writable_start)
            flags |= page_writable;
        kernel_table[address / page_size] = address | flags;
    }
    page_directory[0] = (unsigned)kernel_table | page_present | page_writable;
    page_directory[1] = (unsigned)scratch_table | page_present | page_writable;
    user_table[1] = (unsigned)user_stack | page_present | page_writable | page_user;
    page_directory[2] = (unsigned)user_table | page_present | page_writable | page_user;
    __asm__ volatile ("mov %0, %%cr3" : : "r"((unsigned)page_directory) : "memory");

    unsigned control;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(control));
    control |= (1u << 31) | (1u << 16); /* Paging and supervisor write-protect. */
    __asm__ volatile ("mov %0, %%cr0" : : "r"(control) : "memory");
}

static void set_scratch_page(unsigned slot, unsigned entry)
{
    scratch_table[slot] = entry;
    unsigned address = scratch_base + slot * page_size;
    __asm__ volatile ("invlpg (%0)" : : "r"(address) : "memory");
}

static void memory_test(int test_alias)
{
    unsigned before = free_pages;
    unsigned physical = allocate_page();
    if (!physical) {
        serial_write("No physical page available.\r\n");
        return;
    }

    unsigned entry = physical | page_present | page_writable;
    set_scratch_page(0, entry);
    if (test_alias)
        set_scratch_page(1, physical | page_present);

    volatile unsigned *writable = (void *)scratch_base;
    const volatile unsigned *readable = test_alias ? (void *)(scratch_base + page_size) : writable;
    writable[0] = 0x1234abcd;
    writable[page_size / sizeof *writable - 1] = 0xa5a5a5a5;
    int ok = readable[0] == 0x1234abcd && readable[page_size / sizeof *writable - 1] == 0xa5a5a5a5;

    if (test_alias)
        set_scratch_page(1, 0);
    set_scratch_page(0, 0);
    map_pages(physical, (unsigned long long)physical + page_size, 1);
    ok = ok && free_pages == before;
    if (test_alias)
        serial_write(ok ? "Virtual page test passed.\r\n" : "Virtual page test failed.\r\n");
    else
        serial_write(ok ? "Physical page test passed.\r\n" : "Physical page test failed.\r\n");
}

static void show_emblem(void)
{
    const char *const blocks[] = {" ", "▄", "▀", "█"};
    serial_write("\033[38;2;190;255;0m");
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
                serial_write("Commands: help, about, uptime, meminfo, memtest, vmtest, trap, userdemo, userfault, userwrite, run\r\n");
            else if (same_command(line, "about"))
                serial_write("Barghest Kernel / x86\r\n");
            else if (same_command(line, "uptime")) {
                serial_number(ticks / timer_hz, 10);
                serial_write(" seconds since boot.\r\n");
            } else if (same_command(line, "meminfo")) {
                serial_number(free_pages, 10);
                serial_write(" free physical pages (4 KiB each).\r\n");
            } else if (same_command(line, "memtest")) {
                memory_test(0);
            } else if (same_command(line, "vmtest")) {
                memory_test(1);
            } else if (same_command(line, "trap")) {
                __asm__ volatile ("int3");
            } else if (same_command(line, "userdemo")) {
                run_user_demo(user_demo_start);
            } else if (same_command(line, "userfault")) {
                run_user_demo(user_demo_fault);
            } else if (same_command(line, "userwrite")) {
                run_user_demo(user_demo_write_fault);
            } else if (same_command(line, "run")) {
                if (program_size)
                    run_user_image((unsigned)program_image, program_header_size);
                else
                    serial_write("No boot program loaded.\r\n");
            } else if (length)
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

void kernel_main(unsigned int multiboot_magic, const unsigned *info)
{
    serial_init();
    if (multiboot_magic != 0x2badb002u) {
        serial_write("Barghest: unexpected boot protocol.\r\n");
        return;
    }
    if (!memory_init(info))
        serial_write("Physical memory map unavailable.\r\n");
    load_program(info);
    paging_init();
    interrupts_init();
    serial_write("Barghest kernel booted.\r\n");
    show_emblem();
    console();
}
