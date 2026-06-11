#include "vga.h"

#define VGA_ADDRESS 0xB8000

static uint16_t *const vga_buffer = (uint16_t *)VGA_ADDRESS;
static int vga_row = 0, vga_col = 0;
uint32_t vga_lock = 0;

void spin_lock(uint32_t *lock) {
    while (__sync_lock_test_and_set(lock, 1)) {
        // busy wait
    }
}

void spin_unlock(uint32_t *lock) {
    __sync_lock_release(lock);
}

void vga_clear_nolock(void) {
    for (int i = 0; i < 80 * 25; i++) {
        vga_buffer[i] = (uint16_t)(' ' | (0x07 << 8));
    }
    vga_row = 0; vga_col = 0;
}

void vga_clear(void) {
    spin_lock(&vga_lock);
    vga_clear_nolock();
    spin_unlock(&vga_lock);
}

static void vga_scroll(void) {
    if (vga_row >= 25) {
        for (int i = 0; i < 80 * 24; i++) {
            vga_buffer[i] = vga_buffer[i + 80];
        }
        for (int i = 80 * 24; i < 80 * 25; i++) {
            vga_buffer[i] = (uint16_t)(' ' | (0x07 << 8));
        }
        vga_row = 24;
    }
}

void vga_putc_nolock(char c) {
    if (c == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (c == '\r') {
        vga_col = 0;
    } else if (c == '\b') {
        if (vga_col > 0) {
            vga_col--;
            vga_buffer[vga_row * 80 + vga_col] = (uint16_t)(' ' | (0x07 << 8));
        }
    } else {
        vga_buffer[vga_row * 80 + vga_col] = (uint16_t)(c | (0x07 << 8));
        vga_col++;
        if (vga_col >= 80) {
            vga_col = 0;
            vga_row++;
        }
    }
    vga_scroll();
}

void vga_putc(char c) {
    spin_lock(&vga_lock);
    vga_putc_nolock(c);
    spin_unlock(&vga_lock);
}

void vga_puts_nolock(const char *str) {
    while (*str) vga_putc_nolock(*str++);
}

void vga_puts(const char *str) {
    spin_lock(&vga_lock);
    vga_puts_nolock(str);
    spin_unlock(&vga_lock);
}
