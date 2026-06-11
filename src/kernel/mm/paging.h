#ifndef PAGING_H
#define PAGING_H
#include <stdint.h>

#define PAGE_SIZE 4096

typedef uint32_t page_entry_t;

#define PAGE_PRESENT    (1 << 0)
#define PAGE_WRITABLE   (1 << 1)
#define PAGE_USER       (1 << 2)

void paging_init(void);
void paging_enable(void);

#endif
