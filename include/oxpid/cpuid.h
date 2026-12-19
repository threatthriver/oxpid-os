#ifndef OXPID_CPUID_H
#define OXPID_CPUID_H

#include <oxpid/types.h>

struct cpu_info {
    char     vendor[13];
    char     brand[49];
    uint32_t family;
    uint32_t model;
    uint32_t stepping;
    bool     has_fpu;
    bool     has_pse;
    bool     has_sse;
    bool     has_sse2;
    bool     has_apic;
};

void cpuid_detect(struct cpu_info *out);

#endif /* OXPID_CPUID_H */
