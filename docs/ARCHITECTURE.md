# OXPID OS v1.0.0 Architecture

## 1. Boot Flow
1. Multiboot1 loader loads `build/oxpid-kernel.elf` at `0x00100000` (1 MiB) in 32-bit protected mode.
2. `arch/x86/boot.asm` disables interrupts, establishes a 16 KiB stack, clears `EBP`, and calls `kernel_main(magic, mbi_addr)`.
3. `kernel_main()` initializes in order:
   - `klog_init()`, `serial_init()` (`COM1` 38400 8N1), `vga_init()` (80×25 text)
   - `gdt_init()` (null, kernel CS/DS, user CS/DS, TSS `0x28`), `idt_init()` (exceptions 0–31, IRQs 32–47, `int 0x80` DPL=3 syscall gate)
   - `pmm_init()` (parses Multiboot1 BIOS memory map), `paging_init()` (2-level x86 paging, 16 MiB identity map), `heap_init()` (1 MiB @ `0x400000`)
   - `sched_init()` (`swapper/0` PID 0 + `kworker/0` PID 1)
   - `timer_init(100)` (PIT IRQ0), `keyboard_init()` (PS/2 IRQ1), `rootfs_init()` (VFS + `/etc` + `/proc` + `/data`), `biz_init()`
   - `diskfs_load_all()` (restores OXPIDFS snapshot from ATA disk if present)
   - `sti`, spawns `oxpid_sh_run()`

## 2. Memory Map
| Physical / Virtual Range | Purpose |
|---|---|
| `0x00000000 – 0x000FFFFF` | BIOS data area, VGA text buffer (`0xB8000`) — reserved |
| `0x00100000 – _kernel_end` | Kernel image (`.multiboot`, `.text`, `.rodata`, `.data`, `.bss`) |
| `0x00400000 – 0x004FFFFF` | Kernel heap (`kmalloc` / `kfree`, 1 MiB) |
| PCI BAR0 (typically `0xFD000000`) | VBE 1024×768×32 linear framebuffer (mapped on demand via `paging_map_mmio()`) |

## 3. Linux-Style Syscalls (`int 0x80`)
- `1` (`SYS_exit`) — logs process exit
- `4` (`SYS_write`) — writes to stdout/stderr (`fd` 1/2)
- `20` (`SYS_getpid`) — returns current task PID
- `99` (`SYS_uptime`) — returns elapsed seconds since boot
- `122` (`SYS_uname`) — copies kernel version string

## 4. Persistent Storage (`OXPIDFS`)
- Primary ATA master, 28-bit LBA PIO (512-byte sectors)
- **LBA 1:** Superblock (`magic = 0x5346584F` / `"OXFS"`, version `1`, 4 fixed slot descriptors)
- **Slot 1 (LBA 66+):** Serialized SMB inventory & GST invoice ledger snapshot (auto-restored on boot, saved via `sync`)

## 5. Graphical Desktop (`gui/desktop.c`)
- Programs Bochs/QEMU VBE DISPI (`0x01CE`/`0x01CF`) to `1024×768×32`
- Double-buffered rendering from static `g_backbuf` to avoid flicker
- PS/2 mouse (`IRQ12`) 3-byte packet decoding with bounds clamping
- Rounded alpha-blended windows with shadows, Start Menu, centered taskbar, live IST clock
