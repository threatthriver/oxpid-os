; OXPID OS - Embedded standalone ELF32 user binaries

[bits 32]

global hello_elf_start
global hello_elf_end
global sysinfo_elf_start
global sysinfo_elf_end

section .rodata
align 16
hello_elf_start:
    incbin "build/user/hello.elf"
hello_elf_end:

align 16
sysinfo_elf_start:
    incbin "build/user/sysinfo.elf"
sysinfo_elf_end:
