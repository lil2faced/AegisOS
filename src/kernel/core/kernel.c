#include <stdint.h>
#include "multiboot.h"
#include "mm/paging.h"
#include "idt/idt.h"
#include "drivers/vga/vga.h"
#include "drivers/keyboard/keyboard.h"
#include "kernel.h"

// ---------- Базовый ввод/вывод ----------
unsigned char inb(uint16_t port) {
    unsigned char result;
    __asm__ volatile ("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

// ---------- Физический аллокатор ----------
static uint8_t *bitmap = (uint8_t *)0x100000;
static uint32_t total_pages = 0;
static uint32_t free_pages = 0;
static uint32_t memory_end = 0;

void mm_init(uint32_t mem_upper_kb) {
    uint32_t total_mem_kb = mem_upper_kb + 1024;
    memory_end = total_mem_kb * 1024;
    total_pages = memory_end / PAGE_SIZE;
    free_pages = total_pages;

    for (uint32_t i = 0; i < (1024 * 1024); i++) bitmap[i] = 0;

    uint32_t reserved_pages = (0x400000) / PAGE_SIZE;
    for (uint32_t i = 0; i < reserved_pages; i++) {
        uint32_t byte = i / 8;
        bitmap[byte] |= (1 << (i % 8));
        free_pages--;
    }
}

void* alloc_page(void) {
    for (uint32_t i = 0; i < total_pages; i++) {
        uint32_t byte = i / 8;
        uint8_t bit = i % 8;
        if (!(bitmap[byte] & (1 << bit))) {
            bitmap[byte] |= (1 << bit);
            free_pages--;
            return (void *)(i * PAGE_SIZE);
        }
    }
    return (void *)0;
}

void free_page(void *ptr) {
    uint32_t page = (uint32_t)ptr / PAGE_SIZE;
    if (page < total_pages) {
        uint32_t byte = page / 8;
        uint8_t bit = page % 8;
        if (bitmap[byte] & (1 << bit)) {
            bitmap[byte] &= ~(1 << bit);
            free_pages++;
        }
    }
}

// ---------- PIC ----------
static void pic_remap(void) {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);

    // Разрешаем только IRQ1 (клавиатура)
    outb(0x21, 0xFD);   // 11111101b
    outb(0xA1, 0xFF);
}

// ---------- Команды ----------
char input_buf[128];
int input_pos = 0;

static void vga_put_dec_nolock(uint32_t num) {
    char buf[11] = {0};
    int i = 9;
    if (num == 0) { vga_putc_nolock('0'); return; }
    while (num > 0 && i >= 0) { buf[i--] = '0' + (num % 10); num /= 10; }
    vga_puts_nolock(&buf[i+1]);
}

void process_command(const char *cmd) {
    vga_putc_nolock('\n');
    while (*cmd == ' ') cmd++;
    if (cmd[0] == '\0') return;

    if (cmd[0] == 'h' && cmd[1] == 'e' && cmd[2] == 'l' && cmd[3] == 'p' && (cmd[4] == '\0' || cmd[4] == ' ')) {
        vga_puts_nolock("Commands: help, clear, meminfo\n");
        return;
    }
    if (cmd[0] == 'c' && cmd[1] == 'l' && cmd[2] == 'e' && cmd[3] == 'a' && cmd[4] == 'r' && (cmd[5] == '\0' || cmd[5] == ' ')) {
        vga_clear_nolock();
        return;
    }
    if (cmd[0] == 'm' && cmd[1] == 'e' && cmd[2] == 'm' && cmd[3] == 'i' && cmd[4] == 'n' && cmd[5] == 'f' && cmd[6] == 'o' && (cmd[7] == '\0' || cmd[7] == ' ')) {
        vga_puts_nolock("Total memory: "); vga_put_dec_nolock(memory_end / 1024); vga_puts_nolock(" KB\n");
        vga_puts_nolock("Free pages: "); vga_put_dec_nolock(free_pages); vga_puts_nolock(" ("); vga_put_dec_nolock(free_pages * 4); vga_puts_nolock(" KB)\n");
        return;
    }
    vga_puts_nolock("Unknown command.\n");
}

// ---------- kmain ----------
void kmain(uint32_t magic, void *mb_info_ptr) {
    vga_clear();
    vga_puts("AegisOS Phase 2.5 (Stable Console)\n");

    multiboot_info_t *mbi = (multiboot_info_t *)mb_info_ptr;
    if (magic != 0x2BADB002 || !(mbi->flags & (1 << 0))) {
        vga_puts("ERROR: Multiboot info.\n");
        while (1) __asm__ volatile ("hlt");
    }

    mm_init(mbi->mem_upper);
    vga_puts("Memory OK.\n");

    paging_init();
    paging_enable();
    vga_puts("Paging enabled.\n");

    idt_init();
    pic_remap();

    __asm__ volatile ("sti");
    vga_puts("Welcome! Type 'help' for commands.\n");
    vga_puts("AegisOS> ");

    while (1) {
        __asm__ volatile ("hlt");
    }
}
