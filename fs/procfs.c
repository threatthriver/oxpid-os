#include <oxpid/vfs.h>
#include <oxpid/mm.h>
#include <oxpid/timer.h>
#include <oxpid/cpuid.h>
#include <oxpid/rtc.h>
#include <oxpid/net.h>
#include <oxpid/string.h>

static void append_str(char *buf, size_t max_len, size_t *pos, const char *s) {
    while (*s && *pos + 1 < max_len) {
        buf[(*pos)++] = *s++;
    }
    buf[*pos] = '\0';
}

static void append_uint(char *buf, size_t max_len, size_t *pos, uint32_t v) {
    char tmp[16];
    int i = 0;
    if (v == 0) {
        append_str(buf, max_len, pos, "0");
        return;
    }
    while (v > 0) {
        tmp[i++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    while (i > 0 && *pos + 1 < max_len) {
        buf[(*pos)++] = tmp[--i];
    }
    buf[*pos] = '\0';
}

static void append_2d(char *buf, size_t max_len, size_t *pos, uint32_t v) {
    if (v < 10) {
        append_str(buf, max_len, pos, "0");
    }
    append_uint(buf, max_len, pos, v);
}

static int proc_version(char *buf, size_t max_len) {
    size_t pos = 0;
    append_str(buf, max_len, &pos,
               "OXPID version 1.0.0-i686 (oxpid@build) (gcc 16.2.0 bare-metal) #1 PREEMPT\n");
    return (int)pos;
}

static int proc_meminfo(char *buf, size_t max_len) {
    uint32_t total = pmm_total_kb();
    uint32_t used  = pmm_used_frames() * (PAGE_SIZE / 1024u);
    uint32_t avail = (total > used) ? (total - used) : 0;
    size_t pos = 0;

    append_str(buf, max_len, &pos, "MemTotal:       ");
    append_uint(buf, max_len, &pos, total);
    append_str(buf, max_len, &pos, " kB\nMemFree:        ");
    append_uint(buf, max_len, &pos, avail);
    append_str(buf, max_len, &pos, " kB\nHeapTotal:      ");
    append_uint(buf, max_len, &pos, (uint32_t)heap_total_bytes());
    append_str(buf, max_len, &pos, " B\nHeapUsed:       ");
    append_uint(buf, max_len, &pos, (uint32_t)heap_used_bytes());
    append_str(buf, max_len, &pos, " B\n");
    return (int)pos;
}

static int proc_uptime(char *buf, size_t max_len) {
    size_t pos = 0;
    append_uint(buf, max_len, &pos, timer_seconds());
    append_str(buf, max_len, &pos, ".00 seconds\n");
    return (int)pos;
}

static int proc_cpuinfo(char *buf, size_t max_len) {
    struct cpu_info ci;
    size_t pos = 0;
    cpuid_detect(&ci);

    append_str(buf, max_len, &pos, "processor       : 0\n");
    append_str(buf, max_len, &pos, "vendor_id       : ");
    append_str(buf, max_len, &pos, ci.vendor);
    append_str(buf, max_len, &pos, "\nmodel name      : ");
    append_str(buf, max_len, &pos, ci.brand);
    append_str(buf, max_len, &pos, "\ncpu family      : ");
    append_uint(buf, max_len, &pos, ci.family);
    append_str(buf, max_len, &pos, "\nmodel           : ");
    append_uint(buf, max_len, &pos, ci.model);
    append_str(buf, max_len, &pos, "\nstepping        : ");
    append_uint(buf, max_len, &pos, ci.stepping);
    append_str(buf, max_len, &pos, "\nflags           :");
    if (ci.has_fpu)  append_str(buf, max_len, &pos, " fpu");
    if (ci.has_pse)  append_str(buf, max_len, &pos, " pse");
    if (ci.has_apic) append_str(buf, max_len, &pos, " apic");
    if (ci.has_sse)  append_str(buf, max_len, &pos, " sse");
    if (ci.has_sse2) append_str(buf, max_len, &pos, " sse2");
    append_str(buf, max_len, &pos, "\n");
    return (int)pos;
}

static int proc_rtc(char *buf, size_t max_len) {
    struct rtc_time t;
    size_t pos = 0;
    rtc_read_ist(&t);

    append_uint(buf, max_len, &pos, t.year);
    append_str(buf, max_len, &pos, "-");
    append_2d(buf, max_len, &pos, t.month);
    append_str(buf, max_len, &pos, "-");
    append_2d(buf, max_len, &pos, t.day);
    append_str(buf, max_len, &pos, " ");
    append_2d(buf, max_len, &pos, t.hour);
    append_str(buf, max_len, &pos, ":");
    append_2d(buf, max_len, &pos, t.minute);
    append_str(buf, max_len, &pos, ":");
    append_2d(buf, max_len, &pos, t.second);
    append_str(buf, max_len, &pos, " IST\n");
    return (int)pos;
}

static int proc_filesystems(char *buf, size_t max_len) {
    size_t pos = 0;
    append_str(buf, max_len, &pos,
               "nodev   ramfs\n"
               "nodev   procfs\n"
               "        oxpidfs\n");
    return (int)pos;
}

static int proc_syscalls(char *buf, size_t max_len) {
    size_t pos = 0;
    append_str(buf, max_len, &pos,
               "1   SYS_exit\n"
               "3   SYS_read\n"
               "4   SYS_write\n"
               "5   SYS_open\n"
               "6   SYS_close\n"
               "20  SYS_getpid\n"
               "99  SYS_uptime\n"
               "122 SYS_uname\n"
               "158 SYS_yield\n");
    return (int)pos;
}

static int proc_elf(char *buf, size_t max_len) {
    size_t pos = 0;
    append_str(buf, max_len, &pos,
               "base:   0x01C00000\n"
               "limit:  0x01F00000\n"
               "stack:  0x01E04000 (16 KiB)\n"
               "bins:   /bin/hello /bin/sysinfo\n");
    return (int)pos;
}

static int proc_net(char *buf, size_t max_len) {
    struct net_stats ns;
    char mac_s[18];
    size_t pos = 0;

    net_get_stats(&ns);
    net_format_mac(ns.mac, mac_s);

    append_str(buf, max_len, &pos, "iface   : eth0 (rtl8139)\nstatus  : ");
    append_str(buf, max_len, &pos, ns.up ? "UP\n" : "DOWN\n");
    append_str(buf, max_len, &pos, "mac     : ");
    append_str(buf, max_len, &pos, mac_s);
    append_str(buf, max_len, &pos, "\nrx_pkts : ");
    append_uint(buf, max_len, &pos, ns.rx_packets);
    append_str(buf, max_len, &pos, "\ntx_pkts : ");
    append_uint(buf, max_len, &pos, ns.tx_packets);
    append_str(buf, max_len, &pos, "\narp_seen: ");
    append_uint(buf, max_len, &pos, ns.arp_seen);
    append_str(buf, max_len, &pos, "\nip_seen : ");
    append_uint(buf, max_len, &pos, ns.ip_seen);
    append_str(buf, max_len, &pos, "\n");
    return (int)pos;
}

void rootfs_init(void) {
    vfs_init();

    vfs_mkdir("/bin");
    vfs_mkdir("/etc");
    vfs_mkdir("/proc");
    vfs_mkdir("/tmp");
    vfs_mkdir("/home");
    vfs_mkdir("/var");
    vfs_mkdir("/data");

    vfs_create("/etc/hostname", "oxpid\n");
    vfs_create("/etc/os-release",
               "NAME=\"OXPID OS\"\n"
               "VERSION=\"1.0.0 (i686)\"\n"
               "ID=oxpid\n"
               "PRETTY_NAME=\"OXPID OS 1.0.0\"\n");
    vfs_create("/etc/motd",
               "Welcome to OXPID OS 1.0.0 (i686 bare-metal)\n"
               "Type 'help' for shell commands or 'gui' for the desktop.\n");

    vfs_register_proc("/proc/version",     proc_version);
    vfs_register_proc("/proc/meminfo",     proc_meminfo);
    vfs_register_proc("/proc/uptime",      proc_uptime);
    vfs_register_proc("/proc/cpuinfo",     proc_cpuinfo);
    vfs_register_proc("/proc/rtc",         proc_rtc);
    vfs_register_proc("/proc/filesystems", proc_filesystems);
    vfs_register_proc("/proc/syscalls",    proc_syscalls);
    vfs_register_proc("/proc/elf",         proc_elf);
    vfs_register_proc("/proc/net",         proc_net);
}
