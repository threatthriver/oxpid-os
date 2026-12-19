# OXPID OS v1.0.0

A **from-scratch 32-bit x86 operating system** written in **NASM Assembly + freestanding C99** (no libc, no Linux), combining a **Linux-style kernel architecture** (`task_struct`, VFS, `/proc`, `int 0x80` syscalls, `dmesg`, ATA/OXPIDFS) with a **Windows 11-inspired 1024×768×32 VBE graphical desktop** and built-in **Indian SMB tools**.

## Highlights
- **Linux-inspired kernel core**: GDT (with User Ring-3 + TSS), IDT, 8259 PIC, panic register dump + `EBP` stack trace, real `CR2` page fault reporting, **`int 0x80` syscalls** (`SYS_write`, `SYS_getpid`, `SYS_uptime`, `SYS_uname`, `SYS_exit`)
- **Memory & scheduling**: Multiboot1 BIOS memory map parser, 4 KiB PMM frame allocator, **2-level x86 paging (`CR0.PG=1`)**, dynamic MMIO framebuffer mapping, `kmalloc`/`kfree` heap, `task_struct` scheduler (`swapper/0`, `kworker/0`, `context_switch` in assembly)
- **Hardware drivers**: VGA text console, **bidirectional COM1 serial console**, PIT 100 Hz timer, PS/2 keyboard (IRQ1), **PS/2 mouse (IRQ12)**, **CPUID**, **CMOS RTC (UTC → IST +05:30)**, **ATA PIO 28-bit LBA disk**, **Bochs/QEMU VBE 1024×768×32 linear framebuffer**
- **Filesystems**: VFS + `ramfs` + dynamic `/proc` (`/proc/version`, `/proc/meminfo`, `/proc/uptime`, `/proc/cpuinfo`, `/proc/rtc`, `/proc/filesystems`) + persistent **OXPIDFS** on raw ATA disk (`sync` / auto-restore on boot)
- **Windows 11-style Desktop (`gui`)**: Double-buffered 1024×768×32 Bloom-gradient wallpaper, centered frosted taskbar, 4-pane Start menu, live IST clock, mouse-draggable rounded windows (System Info, File Explorer, GST Billing, Terminal/`dmesg`)
- **Automated Verification**: `make test` runs `tests/qemu_test.py` — **26/26 end-to-end assertions passing** including real reboot persistence over ATA disk.

## Build, Test & Run
```bash
# 1. Install toolchain (macOS Homebrew)
brew install nasm i686-elf-gcc i686-elf-binutils qemu

# 2. Build kernel + 1 MiB raw disk image
make all

# 3. Run automated 26-test QEMU end-to-end suite (includes reboot persistence)
make test

# 4. Boot interactive full-screen QEMU (type 'gui' for the 1024x768 desktop!)
make run
```

## Project Layout
```text
oxpid-os/
├── arch/x86/     # boot.asm, interrupts.asm, switch.asm, linker.ld, gdt.c, idt.c, cpuid.c
├── drivers/      # serial.c, vga.c, timer.c, keyboard.c, mouse.c, rtc.c, ata.c, vbe.c
├── mm/           # pmm.c, paging.c, heap.c
├── fs/           # vfs.c, procfs.c, diskfs.c (OXPIDFS)
├── kernel/       # main.c, kprintf.c, log.c (dmesg), syscall.c (int 0x80), sched.c, biz.c
├── gui/          # font.h (8x8 ASCII), desktop.c (Windows 11-style desktop)
├── shell/        # sh.c (Unix + SMB shell)
├── lib/          # string.c
├── include/oxpid/# Kernel headers
├── tests/        # qemu_test.py (26 automated QEMU tests)
└── docs/         # ARCHITECTURE.md + GitHub Pages index.html
```

## Shell Commands
- **Unix:** `ls [dir]`, `cd <dir>`, `pwd`, `mkdir <dir>`, `cat <file>`, `wc <file>`, `touch <file>`, `write <file> <text>`, `append <file> <text>`, `rm <file>`, `echo`, `ps`, `free`, `uptime`, `uname [-a]`, `date`, `dmesg`, `syscall`, `sync`, `load`, `clear`, `reboot`, `poweroff`
- **Desktop:** `gui` (launches 1024×768×32 Windows 11-style desktop; press `ESC` or click **Exit GUI** to return)
- **Indian SMB:** `gst <amount> <rate> [inter]`, `calc <a> <op> <b>`, `inv list | add <name> <qty> <inr> | rm <name>`, `bill <party> <amount> <gst%>`, `bills`

## License
MIT License — see [LICENSE](LICENSE).
