#include <oxpid/cpuid.h>
#include <oxpid/string.h>

static void cpuid_call(uint32_t leaf, uint32_t *eax, uint32_t *ebx, uint32_t *ecx, uint32_t *edx) {
    __asm__ volatile ("cpuid"
                      : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
                      : "a"(leaf), "c"(0));
}

void cpuid_detect(struct cpu_info *out) {
    uint32_t eax, ebx, ecx, edx;
    uint32_t max_basic, max_ext;

    memset(out, 0, sizeof(*out));

    /* Vendor string */
    cpuid_call(0, &max_basic, &ebx, &ecx, &edx);
    memcpy(out->vendor + 0, &ebx, 4);
    memcpy(out->vendor + 4, &edx, 4);
    memcpy(out->vendor + 8, &ecx, 4);
    out->vendor[12] = '\0';

    /* Family/model/stepping and feature flags */
    if (max_basic >= 1) {
        cpuid_call(1, &eax, &ebx, &ecx, &edx);
        out->stepping = eax & 0x0Fu;
        out->model    = (eax >> 4) & 0x0Fu;
        out->family   = (eax >> 8) & 0x0Fu;
        if (out->family == 0x0F) {
            out->family += (eax >> 20) & 0xFFu;
        }
        if (out->family == 0x06 || out->family == 0x0F) {
            out->model += ((eax >> 16) & 0x0Fu) << 4;
        }
        out->has_fpu  = (edx & (1u << 0)) != 0;
        out->has_pse  = (edx & (1u << 3)) != 0;
        out->has_apic = (edx & (1u << 9)) != 0;
        out->has_sse  = (edx & (1u << 25)) != 0;
        out->has_sse2 = (edx & (1u << 26)) != 0;
    }

    /* Brand string (0x80000002..0x80000004) */
    cpuid_call(0x80000000u, &max_ext, &ebx, &ecx, &edx);
    if (max_ext >= 0x80000004u) {
        uint32_t *dst = (uint32_t *)out->brand;
        for (uint32_t leaf = 0x80000002u; leaf <= 0x80000004u; leaf++) {
            cpuid_call(leaf, &eax, &ebx, &ecx, &edx);
            *dst++ = eax;
            *dst++ = ebx;
            *dst++ = ecx;
            *dst++ = edx;
        }
        out->brand[48] = '\0';
    } else {
        memcpy(out->brand, "Generic i686 Processor", 23);
    }
}
