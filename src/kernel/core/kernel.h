#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>

// Ввод/вывод
unsigned char inb(uint16_t port);
void outb(uint16_t port, uint8_t value);

// Команды
extern char input_buf[128];
extern int input_pos;
void process_command(const char *cmd);

// Память
void mm_init(uint32_t mem_upper_kb);
void* alloc_page(void);
void free_page(void *ptr);

#endif
