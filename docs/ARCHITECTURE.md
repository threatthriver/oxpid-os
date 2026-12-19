# OXPID OS Architecture

## 1. Boot Flow
1. GRUB or QEMU (`-kernel`) loads `build/oxpid-os.bin` at physical address `0x00100000` (1 MiB) in 32-bit protected mode using the Multiboot1 header (`0x1BADB002`) in `boot/boot.asm`.
2. `boot.asm` disables interrupts, sets up a 16 KiB kernel stack, pushes Multiboot magic + info pointer, and calls `kernel_main()`.
3. `kernel_main()` initializes hardware in order:
   - `vga_init()` — 80×25 VGA text console (`0xB8000`)
   - `gdt_init()` — flat 4 GiB code/data segments (`0x08` / `0x10`)
   - `idt_init()` — 256-entry IDT + 8259 PIC remap (IRQs 0–15 → vectors 32–47)
   - `pmm_init()` — 4 KiB frame bitmap allocator (up to 128 MiB)
   - `heap_init()` — 1 MiB kernel heap at `0x00400000`
   - `timer_init(100)` — PIT channel 0 at 100 Hz (IRQ0)
   - `keyboard_init()` — PS/2 scancode ring buffer (IRQ1)
   - `biz_store_init()` — preloads sample Indian SMB stock items
   - Enables interrupts (`sti`) and starts `shell_run()`.

## 2. Memory Map (Initial)
| Physical Range | Purpose |
|---|---|
| `0x00000000` – `0x000FFFFF` | Low memory, BIOS data area, VGA buffer (`0xB8000`) — reserved |
| `0x00100000` – `_kernel_end` | OXPID OS kernel image (`.text`, `.rodata`, `.data`, `.bss`) — reserved |
| `0x00400000` – `0x004FFFFF` | Kernel heap (`kmalloc` / `kfree`, 1 MiB) |
| Above `_kernel_end` | Free 4 KiB frames managed by PMM bitmap |

## 3. Drivers & Subsystems
- **GDT (`kernel/gdt.c`)**: Flat 32-bit null, kernel code, and kernel data descriptors.
- **IDT & PIC (`kernel/idt.c`, `boot/isr.asm`)**: CPU exception panic handler (0–31) and hardware IRQ dispatcher (32–47) with EOI handling.
- **PMM (`kernel/pmm.c`)**: Bitmap frame allocator supporting up to 32,768 frames (128 MiB).
- **Heap (`kernel/heap.c`)**: Linked-list first-fit allocator with block splitting and forward coalescing.
- **VGA (`kernel/vga.c`)**: Direct memory-mapped `0xB8000` driver with 16-color support, scrolling, and CRTC hardware cursor (`0x3D4`/`0x3D5`).
- **PIT Timer (`kernel/timer.c`)**: Generates IRQ0 ticks at 100 Hz for `uptime`.
- **PS/2 Keyboard (`kernel/keyboard.c`)**: Reads port `0x60`, handles Shift, Backspace, Enter, and buffers characters in a 128-byte ring buffer.
- **CMOS RTC (`kernel/rtc.c`)**: Reads ports `0x70`/`0x71`, converts BCD → binary, and applies **UTC → IST (+05:30)** with month/year rollover handling.
- **ATA PIO (`kernel/ata.c`)**: Polling 28-bit LBA single-sector read/write (`0x1F0`–`0x1F7`) with cache flush.

## 4. BitFS Disk Format (`kernel/bitfs.c`)
Minimal raw-disk persistence layer for `biz_store`:
- **LBA 1 — Superblock**:
  - `magic` (`uint32_t`): `0x53465442` (`"BTFS"`)
  - `version` (`uint32_t`): `1`
  - `data_bytes` (`uint32_t`): exact snapshot byte length
  - `sector_count` (`uint32_t`): number of 512-byte payload sectors
- **LBA 2..N — Payload**: Serialized `biz_snapshot` containing inventory items and GST invoice ledger entries.
