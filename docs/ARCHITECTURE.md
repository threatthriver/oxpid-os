# OXPID OS v1.0.0 Architecture

## 1. Boot Flow
1. Multiboot1 loader loads `build/oxpid-kernel.elf` at `0x00100000` (1 MiB) in 32-bit protected mode.
2. `arch/x86/boot.asm` disables interrupts, sets up a 16 KiB stack, clears `EBP`, and calls `kernel_main(magic, mbi_addr)`.
3. `kernel_main()` initializes `klog`, `serial`, `vga`, `gdt`, `idt`, `syscall`, `pmm`, `paging`, `heap`, `sched`, `timer`, `keyboard`, `rootfs`, restores persistent VFS from `OXPIDFS` if present, enables interrupts (`sti`), and launches `/sbin/init` shell.

## 2. Memory Map
| Range | Purpose |
|---|---|
| `0x00000000 – 0x000FFFFF` | BIOS area, VGA text buffer (`0xB8000`) — reserved |
| `0x00100000 – _kernel_end` | Kernel image (`.multiboot`, `.text`, `.rodata`, `.data`, `.bss`) |
| `0x00800000 – 0x008FFFFF` | Kernel heap (`kmalloc` / `kfree`, 1 MiB — above kernel + 3 MiB GUI backbuffer) |
| `0x00C00000 – 0x00EFFFFF` | Isolated ELF32 user-program window (`PT_LOAD` segments + Ring-3 stack ending at `0x00E04000`) |
| PCI BAR0 (typically `0xFD000000`) | VBE 1024×768×32 linear framebuffer (mapped dynamically via `paging_map_mmio()`) |

## 3. Linux-Style Syscalls (`int 0x80`)
- `1` (`SYS_exit`), `3` (`SYS_read`), `4` (`SYS_write`), `5` (`SYS_open`), `6` (`SYS_close`), `20` (`SYS_getpid`), `99` (`SYS_uptime`), `122` (`SYS_uname`)

## 4. Generic Persistent Storage (`OXPIDFS`)
- Primary ATA master, 28-bit LBA PIO (512-byte sectors)
- **LBA 1:** Superblock (`magic = 0x5346584F` / `"OXFS"`, version `1`, 4 fixed slots)
- **Slot 0 (LBA 2+):** Serialized VFS snapshot of all regular files and directories (`sync` / auto-restore on boot)

## 5. Graphical Desktop (`gui/desktop.c`)
- Bochs/QEMU VBE DISPI `1024×768×32`, double-buffered rendering, PS/2 mouse (`IRQ12`)
- Windows: **System Info**, **File Explorer**, **Task Manager**, **Terminal (`dmesg`)**
