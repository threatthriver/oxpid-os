# OXPID OS v1.0.0

A clean, **from-scratch 32-bit x86 base operating system** written in **NASM Assembly + freestanding C99** (no libc, no Linux). Designed as a minimal, general-purpose OS foundation that developers and teams can build their own custom operating systems, appliances, and applications on top of.

## Core Subsystems
- **CPU, Interrupts & Syscalls:** GDT (Ring-0 + Ring-3 + TSS `0x28`), 256-entry IDT, 8259 PIC, CPU exception panic dump (`CR2` + `EBP` stack trace), `CPUID` detection, **`int 0x80` Linux i386-style syscalls** (`SYS_exit`, `SYS_read`, `SYS_write`, `SYS_open`, `SYS_close`, `SYS_getpid`, `SYS_uptime`, `SYS_uname`) with a 16-slot VFS file-descriptor table and true Ring-3 user mode (`ring3`)
- **Memory & Scheduling:** Multiboot1 BIOS memory map parser, 4 KiB PMM frame allocator, **2-level x86 paging (`CR0.PG=1`)**, dynamic MMIO mapping (`paging_map_mmio()`), `kmalloc`/`kfree` heap, `task_struct` scheduler (`swapper/0`, `kworker/0`, assembly `context_switch`)
- **Filesystems & Storage:** VFS + `ramfs` + dynamic `/proc` (`/proc/version`, `/proc/meminfo`, `/proc/uptime`, `/proc/cpuinfo`, `/proc/rtc`, `/proc/filesystems`) + **ATA PIO 28-bit LBA disk driver** + persistent **OXPIDFS** (auto-saves/restores VFS files across reboots via `sync` / `load`)
- **Drivers & Console:** VGA 80×25 text console, **bidirectional COM1 serial console**, PIT 100 Hz timer, PS/2 keyboard (`IRQ1`), **PS/2 mouse (`IRQ12`)**, CMOS RTC (`UTC` → `IST`), **Bochs/QEMU VBE 1024×768×32 linear framebuffer**
- **Graphical Desktop (`gui`):** Double-buffered 1024×768×32 Windows 11-inspired desktop with centered taskbar, Start Menu, live clock, and mouse-draggable rounded windows (**System Info**, **File Explorer**, **Task Manager**, **Terminal/`dmesg`**)

## Build, Test & Run
```bash
# Install toolchain (macOS Homebrew)
brew install nasm i686-elf-gcc i686-elf-binutils qemu

# Build kernel + 1 MiB raw disk image
make all

# Run automated QEMU end-to-end tests (includes reboot VFS persistence)
make test

# Boot full-screen in QEMU (type 'gui' to launch the 1024x768 desktop)
make run
```

## Shell Commands
- **Files:** `ls [dir]`, `cd <dir>`, `pwd`, `mkdir <dir>`, `cat <file>`, `wc <file>`, `touch <file>`, `write <file> <text>`, `append <file> <text>`, `rm <file>`, `cp <src> <dst>`, `mv <src> <dst>`, `grep <pattern> <file>`, `head [-n N] <file>`, `tail [-n N] <file>`, `stat <file>`, `hexdump <file>`, `history`
- **System:** `uname [-a|-r]`, `whoami`, `hostname`, `sleep <ms>`, `ps`, `free`, `uptime`, `date`, `dmesg`, `syscall`, `ring3`, `exec [/bin/hello|/bin/sysinfo]`
- **Tools:** `env`, `export KEY=VALUE`, `unset KEY` (`$VAR` expansion + `>` / `>>` redirection in `echo`), `which <cmd>`, `expr <a> <op> <b>`, `seq [start] <end>`
- **Storage:** `sync`, `load`
- **UI / Power:** `gui`, `clear`, `echo ...`, `reboot`, `poweroff`

## Building Your Own OS on Top of OXPID OS
- Add custom syscalls in `kernel/syscall.c` and `include/oxpid/syscall.h`
- Add new virtual files under `/proc` or `/etc` in `fs/procfs.c`
- Add new shell commands in `shell/sh.c`
- Add new desktop windows/apps in `gui/desktop.c`

## License
MIT License — see [LICENSE](LICENSE).
