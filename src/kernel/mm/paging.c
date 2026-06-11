#include "paging.h"
#include <stddef.h>

extern void* alloc_page(void);

static page_entry_t *page_directory = NULL;

static void map_table(page_entry_t *table, uint32_t phys_start, uint32_t flags) {
    for (int i = 0; i < 1024; i++) {
        table[i] = (phys_start + i * PAGE_SIZE) | flags;
    }
}

void paging_init(void) {
    page_directory = (page_entry_t *)alloc_page();
    if (page_directory == NULL) {
        while (1) __asm__ volatile ("hlt");
    }

    for (int i = 0; i < 1024; i++) {
        page_directory[i] = 0;
    }

    // Первые 4 МБ (0-0x400000) – identity mapping
    page_entry_t *first_table = (page_entry_t *)alloc_page();
    if (first_table == NULL) while (1) __asm__ volatile ("hlt");
    map_table(first_table, 0x00000000, PAGE_PRESENT | PAGE_WRITABLE);

    // Следующие 4 МБ (0x400000-0x800000) – для аллокатора и стеков (на будущее)
    page_entry_t *second_table = (page_entry_t *)alloc_page();
    if (second_table) {
        map_table(second_table, 0x00400000, PAGE_PRESENT | PAGE_WRITABLE);
        page_directory[1] = (uint32_t)second_table | PAGE_PRESENT | PAGE_WRITABLE;
    }

    page_directory[0] = (uint32_t)first_table | PAGE_PRESENT | PAGE_WRITABLE;
}

void paging_enable(void) {
    if (page_directory == NULL) return;

    __asm__ volatile ("mov %0, %%cr3" : : "r"((uint32_t)page_directory));

    uint32_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0));
}
