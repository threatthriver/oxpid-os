# OXPID OS v1.0.0 - From-Scratch 32-bit x86 Kernel Makefile

NASM := nasm
CC   := i686-elf-gcc
LD   := i686-elf-ld
QEMU := qemu-system-i386

CFLAGS  := -std=gnu99 -ffreestanding -fno-builtin -fno-stack-protector \
           -nostdlib -Wall -Wextra -Werror -O2 -Iinclude
LDFLAGS := -T arch/x86/linker.ld -nostdlib

ASM_SRCS := arch/x86/boot.asm \
            arch/x86/interrupts.asm \
            arch/x86/switch.asm \
            arch/x86/usermode.asm \
            arch/x86/user_bins.asm

C_SRCS   := arch/x86/gdt.c \
            arch/x86/idt.c \
            arch/x86/cpuid.c \
            mm/pmm.c \
            mm/paging.c \
            mm/heap.c \
            fs/vfs.c \
            fs/procfs.c \
            fs/diskfs.c \
            shell/sh.c \
            lib/string.c \
            drivers/serial.c \
            drivers/vga.c \
            drivers/timer.c \
            drivers/keyboard.c \
            drivers/rtc.c \
            drivers/ata.c \
            drivers/mouse.c \
            drivers/vbe.c \
            drivers/rtl8139.c \
            net/net.c \
            gui/theme.c \
            gui/gfx.c \
            gui/text.c \
            gui/wallpaper.c \
            gui/icons.c \
            gui/shell_ui.c \
            gui/apps/app_system.c \
            gui/apps/app_files.c \
            gui/apps/app_tasks.c \
            gui/apps/app_term.c \
            gui/apps/app_logs.c \
            gui/apps/app_calc.c \
            gui/apps/app_notes.c \
            gui/apps/app_clock.c \
            gui/apps/app_settings.c \
            gui/desktop.c \
            kernel/kprintf.c \
            kernel/log.c \
            kernel/syscall.c \
            kernel/usermode.c \
            kernel/elf.c \
            kernel/sched.c \
            kernel/main.c

BUILD_DIR  := build
ASM_OBJS   := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))
C_OBJS     := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))
OBJS       := $(ASM_OBJS) $(C_OBJS)
KERNEL_BIN := $(BUILD_DIR)/oxpid-kernel.elf
DISK_IMG   := $(BUILD_DIR)/oxpid-disk.img
USER_HELLO   := $(BUILD_DIR)/user/hello.elf
USER_SYSINFO := $(BUILD_DIR)/user/sysinfo.elf

.PHONY: all disk run run-serial test clean

all: $(KERNEL_BIN) $(DISK_IMG)

$(BUILD_DIR)/user/hello.o: user/hello.asm
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $< -o $@

$(USER_HELLO): $(BUILD_DIR)/user/hello.o user/user.ld
	@mkdir -p $(dir $@)
	$(LD) -T user/user.ld -nostdlib $< -o $@

$(BUILD_DIR)/user/sysinfo.o: user/sysinfo.asm
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $< -o $@

$(USER_SYSINFO): $(BUILD_DIR)/user/sysinfo.o user/user.ld
	@mkdir -p $(dir $@)
	$(LD) -T user/user.ld -nostdlib $< -o $@

$(BUILD_DIR)/arch/x86/user_bins.o: arch/x86/user_bins.asm $(USER_HELLO) $(USER_SYSINFO)
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $< -o $@

$(BUILD_DIR)/%.o: %.asm
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $< -o $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_BIN): $(OBJS) arch/x86/linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "Built $(KERNEL_BIN)"

$(DISK_IMG):
	@mkdir -p $(BUILD_DIR)
	@if [ ! -f $(DISK_IMG) ]; then dd if=/dev/zero of=$(DISK_IMG) bs=1024 count=1024 status=none; fi
	@echo "Ready $(DISK_IMG)"

disk: $(DISK_IMG)

HOST_RES ?= $(shell python3 -c 'import re,subprocess; out=subprocess.check_output(["system_profiler","SPDisplaysDataType"],text=True); m=re.search(r"Resolution:\s*(\d+)\s*x\s*(\d+)(.*)",out); w,h,r=(int(m.group(1)),int(m.group(2)),m.group(3)) if m else (1280,800,""); w,h=(w//2,h//2) if ("Retina" in r or w>=2000) else (w,h); w=max(640,min(1920,(w//8)*8)); h=max(480,min(1200,(h//8)*8)); print(f"{w}x{h}")' 2>/dev/null || echo 1280x800)

run: all
	@echo "Auto-detected display resolution: $(HOST_RES)"
	$(QEMU) -kernel $(KERNEL_BIN) -append "res=$(HOST_RES)" \
	        -drive file=$(DISK_IMG),format=raw,index=0,media=disk \
	        -netdev user,id=n0 -device rtl8139,netdev=n0 \
	        -display cocoa,zoom-to-fit=on -full-screen -serial stdio -m 64M

run-serial: all
	$(QEMU) -kernel $(KERNEL_BIN) -drive file=$(DISK_IMG),format=raw,index=0,media=disk \
	        -netdev user,id=n0 -device rtl8139,netdev=n0 \
	        -display none -serial stdio -m 64M

test: all
	python3 tests/qemu_test.py

clean:
	rm -rf $(BUILD_DIR)
