#ifndef VGA_H
#define VGA_H
#include <stdint.h>

void vga_clear(void);
void vga_putc_nolock(char c);
void vga_puts_nolock(const char *str);
void vga_putc(char c);      // с блокировкой (если понадобится)
void vga_puts(const char *str);
void vga_clear_nolock(void);

extern uint32_t vga_lock;
void spin_lock(uint32_t *lock);
void spin_unlock(uint32_t *lock);

#endif
