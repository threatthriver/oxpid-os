# OXPID OS

A lightweight, **from-scratch 32-bit x86 bare-metal operating system kernel** written in **NASM Assembly + freestanding C** (no libc, no Linux, no external dependencies), designed for **Indian small businesses (MSMEs)**.

## Highlights
- **Zero-dependency kernel** (~29 KB compiled binary `build/oxpid-os.bin`)
- **Multiboot1 bootable** in QEMU or via GRUB ISO
- **From-scratch core subsystems**: GDT, IDT, 8259 PIC, PIT timer (100 Hz), PS/2 keyboard driver, VGA text console, physical memory frame allocator (PMM), `kmalloc`/`kfree` heap allocator, CMOS RTC clock (UTC → **IST +05:30**), ATA PIO disk driver, and custom **BitFS** persistence format
- **Built-in Indian SMB shell**: GST calculator (`CGST`/`SGST`/`IGST`), stock/inventory tracking with `[LOW]` alerts, GST invoice ledger, and raw-disk `save`/`load`

## Project Structure
```text
oxpid-os/
├── Makefile                 # Builds kernel binary, GRUB ISO, QEMU run, host C check
├── linker.ld                # Places Multiboot1 header and kernel at 1 MiB
├── .gitignore
├── LICENSE
├── README.md
├── docs/
│   └── ARCHITECTURE.md      # Memory map, boot flow, drivers, BitFS format
├── include/
│   └── types.h              # Freestanding integer, bool, and uintptr types
├── boot/
│   ├── boot.asm             # Multiboot1 header, 16 KiB stack, calls kernel_main()
│   └── isr.asm              # GDT/IDT reload + exception (0-31) & IRQ (32-47) stubs
└── kernel/
    ├── kernel.c             # Kernel entry & hardware initialization
    ├── gdt.c / gdt.h        # Flat 32-bit Global Descriptor Table
    ├── idt.c / idt.h        # IDT + 8259 PIC remap + IRQ dispatch
    ├── pmm.c / pmm.h        # Physical memory frame allocator (4 KiB bitmap)
    ├── heap.c / heap.h      # Kernel heap allocator (first-fit split & coalesce)
    ├── rtc.c / rtc.h        # CMOS RTC driver (UTC -> IST +05:30)
    ├── ata.c / ata.h        # Raw ATA PIO 28-bit LBA sector read/write driver
    ├── bitfs.c / bitfs.h    # Minimal raw-disk persistence format ("BTFS")
    ├── ports.h              # x86 port I/O (inb, outb, inw, outw, io_wait)
    ├── vga.c / vga.h        # 80x25 VGA text mode driver (colors, scroll, cursor)
    ├── timer.c / timer.h    # PIT 8253/8254 timer (100 Hz)
    ├── keyboard.c / .h      # PS/2 scancode driver (IRQ1, Shift, Backspace, Enter)
    ├── string.c / string.h  # Freestanding string/memory/number utilities
    ├── biz_store.c / .h     # SMB inventory & GST billing ledger
    └── shell.c / shell.h    # Interactive shell
```

## Shell Commands
| Command | Description |
|---|---|
| `help` | List all available commands |
| `about` | Show OXPID OS summary |
| `uname` | Show kernel version |
| `uptime` | Show seconds since boot |
| `mem` | Show PMM frame and kernel heap usage |
| `time` | Read hardware CMOS clock converted to **IST (+05:30)** |
| `gst <amount> <rate> [inter]` | Calculate **CGST/SGST** (intra-state) or **IGST** (inter-state) |
| `inv list` | List inventory items with `[LOW]` stock alerts |
| `inv add <name> <qty> <inr>` | Add or update an inventory item |
| `bill <party> <amount> <gst%>` | Create a GST invoice in the session ledger |
| `bills` | List all invoices |
| `save` / `load` | Persist/restore stock & invoices on raw ATA disk via **BitFS** |
| `clear` / `echo <text>` | Clear screen / print text |
| `reboot` / `halt` | Reboot or halt the CPU safely |

## Build & Run (macOS)

Install the cross-compiler toolchain and emulator:
```bash
brew install nasm i686-elf-gcc i686-elf-binutils qemu
```

Compile the kernel:
```bash
make all
```

Create a 1 MiB raw disk image (for BitFS `save`/`load`) and boot in QEMU:
```bash
dd if=/dev/zero of=build/bitfs.img bs=1024 count=1024
qemu-system-i386 -kernel build/oxpid-os.bin \
  -drive file=build/bitfs.img,format=raw,index=0,media=disk -m 64M
```

Optional bootable GRUB ISO:
```bash
brew install i686-elf-grub xorriso
make iso
```

Check C syntax without installing the cross-compiler:
```bash
make check-c
```

## Roadmap
- [ ] Paging & virtual memory isolation
- [ ] Preemptive multitasking / round-robin scheduler
- [ ] Custom MBR Stage 1/2 bootloader
- [ ] Framebuffer GUI & Devanagari/Unicode font support
- [ ] FAT32 / journaling filesystem improvements
