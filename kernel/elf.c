#include <oxpid/elf.h>
#include <oxpid/console.h>
#include <oxpid/string.h>

extern void usermode_enter_ring3(uint32_t entry_eip, uint32_t user_esp);
extern void paging_allow_user_range(uint32_t start_addr, uint32_t size_bytes);

int elf_load_and_run(const uint8_t *image, uint32_t size) {
    if (image == NULL || size < sizeof(struct elf32_ehdr)) {
        kprintf("[elf] error: image too small\n");
        return -1;
    }

    const struct elf32_ehdr *ehdr = (const struct elf32_ehdr *)image;

    if (ehdr->e_ident[0] != ELFMAG0 ||
        ehdr->e_ident[1] != ELFMAG1 ||
        ehdr->e_ident[2] != ELFMAG2 ||
        ehdr->e_ident[3] != ELFMAG3) {
        kprintf("[elf] error: invalid ELF magic\n");
        return -1;
    }

    if (ehdr->e_ident[4] != ELFCLASS32 ||
        ehdr->e_ident[5] != ELFDATA2LSB ||
        ehdr->e_type != ET_EXEC ||
        ehdr->e_machine != EM_386) {
        kprintf("[elf] error: unsupported ELF32 executable format\n");
        return -1;
    }

    if (ehdr->e_entry < USER_ELF_BASE || ehdr->e_entry >= USER_ELF_LIMIT) {
        kprintf("[elf] error: entry point outside user window\n");
        return -1;
    }

    if (ehdr->e_phoff + (uint32_t)ehdr->e_phnum * sizeof(struct elf32_phdr) > size) {
        kprintf("[elf] error: truncated program headers\n");
        return -1;
    }

    const struct elf32_phdr *phdrs = (const struct elf32_phdr *)(image + ehdr->e_phoff);
    bool loaded_any = false;

    for (uint16_t i = 0; i < ehdr->e_phnum; i++) {
        const struct elf32_phdr *ph = &phdrs[i];
        if (ph->p_type != PT_LOAD) {
            continue;
        }
        if (ph->p_vaddr < USER_ELF_BASE ||
            ph->p_vaddr + ph->p_memsz > USER_ELF_LIMIT ||
            ph->p_filesz > ph->p_memsz ||
            ph->p_offset + ph->p_filesz > size) {
            kprintf("[elf] error: invalid PT_LOAD segment %u\n", (uint32_t)i);
            return -1;
        }

        uint8_t *dst = (uint8_t *)(uintptr_t)ph->p_vaddr;
        memset(dst, 0, ph->p_memsz);
        if (ph->p_filesz > 0) {
            memcpy(dst, image + ph->p_offset, ph->p_filesz);
        }
        paging_allow_user_range(ph->p_vaddr, ph->p_memsz);
        loaded_any = true;
    }

    if (!loaded_any) {
        kprintf("[elf] error: no PT_LOAD segments\n");
        return -1;
    }

    /* Map isolated user stack just below USER_STACK_TOP */
    uint32_t ustack_base = USER_STACK_TOP - USER_STACK_SZ;
    memset((void *)(uintptr_t)ustack_base, 0, USER_STACK_SZ);
    paging_allow_user_range(ustack_base, USER_STACK_SZ);

    kprintf("[elf] Executing ELF32 @ 0x%x (size=%u bytes)\n", ehdr->e_entry, size);
    usermode_enter_ring3(ehdr->e_entry, USER_STACK_TOP);
    return 0;
}
