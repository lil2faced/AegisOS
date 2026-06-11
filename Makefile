ASM := nasm
CC  := gcc
LD  := ld

ASMFLAGS := -f elf32
CFLAGS   := -m32 -c -ffreestanding -O2 -Wall -Wextra -I src/kernel
LDFLAGS  := -m elf_i386 -T src/kernel/linker.ld

# Объектные файлы в соответствии с новой структурой
OBJ := src/boot/boot.o \
       src/boot/interrupts.o \
       src/kernel/core/kernel.o \
       src/kernel/mm/paging.o \
       src/kernel/idt/idt.o \
       src/kernel/idt/isr.o \
       src/kernel/drivers/vga/vga.o \
       src/kernel/drivers/keyboard/keyboard.o

TARGET := kernel.elf

all: $(TARGET)

$(TARGET): $(OBJ)
	$(LD) $(LDFLAGS) -o $@ $^

# Правила сборки для .asm
src/boot/%.o: src/boot/%.asm
	$(ASM) $(ASMFLAGS) -o $@ $<

# Правила для .c
src/kernel/%.o: src/kernel/%.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET)
	qemu-system-i386 -kernel $(TARGET)
