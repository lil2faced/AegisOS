#include <stdint.h>
#include "idt.h"

extern void outb(uint16_t port, uint8_t value);
extern unsigned char inb(uint16_t port);
extern void vga_putc_nolock(char c);
extern void vga_puts_nolock(const char *str);
extern char scancode_to_ascii(uint8_t scancode);

extern char input_buf[128];
extern int input_pos;
extern void process_command(const char *cmd);

typedef struct {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_num, err_code;
    uint32_t eip, cs, eflags, user_esp, ss;
} registers_t;

void isr_handler(registers_t *regs) {
    (void)regs;
    while (1) __asm__ volatile ("hlt");
}

void irq_handler(registers_t *regs) {
    // EOI сначала
    if (regs->int_num >= 40) outb(0xA0, 0x20);
    outb(0x20, 0x20);

    if (regs->int_num == 33) {   // IRQ1 (клавиатура)
        uint8_t scancode = inb(0x60);
        char ascii = scancode_to_ascii(scancode);
        if (ascii) {
            if (ascii == '\n') {
                input_buf[input_pos] = '\0';
                vga_putc_nolock('\n');
                process_command(input_buf);
                input_pos = 0;
                vga_puts_nolock("AegisOS> ");
            } else if (ascii == '\b') {
                if (input_pos > 0) {
                    input_pos--;
                    vga_putc_nolock('\b');
                }
            } else {
                if (input_pos < 127) {
                    input_buf[input_pos++] = ascii;
                    vga_putc_nolock(ascii);
                }
            }
        }
    }
}
