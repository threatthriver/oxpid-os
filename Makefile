# OXPID OS - Bare-metal x86 Kernel Makefile
#
# Required tools on macOS (via Homebrew):
#   brew install nasm i686-elf-gcc i686-elf-binutils qemu
# Optional (for bootable ISO):
#   brew install i686-elf-grub xorriso

NASM    := nasm
CC      := i686-elf-gcc
LD      := i686-elf-ld
QEMU    := qemu-system-i386

CFLAGS  := -std=gnu99 -ffreestanding -fno-builtin -fno-stack-protector \
           -nostdlib -Wall -Wextra -O2 -Iinclude -Ikernel
LDFLAGS := -T linker.ld -nostdlib

ASM_SRCS := boot/boot.asm boot/isr.asm
C_SRCS   := kernel/kernel.c \
            kernel/gdt.c \
            kernel/idt.c \
            kernel/pmm.c \
            kernel/heap.c \
            kernel/rtc.c \
            kernel/ata.c \
            kernel/bitfs.c \
            kernel/vga.c \
            kernel/keyboard.c \
            kernel/timer.c \
            kernel/string.c \
            kernel/biz_store.c \
            kernel/shell.c

BUILD_DIR := build
ASM_OBJS  := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))
C_OBJS    := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))
OBJS      := $(ASM_OBJS) $(C_OBJS)

KERNEL_BIN := $(BUILD_DIR)/oxpid-os.bin
ISO_FILE   := $(BUILD_DIR)/oxpid-os.iso

.PHONY: all run iso clean check-c

all: $(KERNEL_BIN)

$(BUILD_DIR)/%.o: %.asm
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $< -o $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_BIN): $(OBJS) linker.ld
	@mkdir -p $(BUILD_DIR)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "Built $(KERNEL_BIN)"

# Direct boot in QEMU using Multiboot kernel loader
run: $(KERNEL_BIN)
	$(QEMU) -kernel $(KERNEL_BIN) -m 64M

# Build bootable GRUB ISO
iso: $(KERNEL_BIN)
	@mkdir -p $(BUILD_DIR)/iso/boot/grub
	cp $(KERNEL_BIN) $(BUILD_DIR)/iso/boot/oxpid-os.bin
	printf 'set timeout=0\nset default=0\nmenuentry "OXPID OS (Indian SMB Edition)" {\n\tmultiboot /boot/oxpid-os.bin\n}\n' > $(BUILD_DIR)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO_FILE) $(BUILD_DIR)/iso
	@echo "Built $(ISO_FILE)"

# Syntax/type check all C kernel files with host clang (works without cross-compiler)
check-c:
	clang -std=gnu99 -ffreestanding -fno-builtin -fno-stack-protector -Wall -Wextra \
	      -fsyntax-only -Iinclude -Ikernel $(C_SRCS)
	@echo "All C kernel files passed syntax & warning checks."

clean:
	rm -rf $(BUILD_DIR)
