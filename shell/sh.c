#include <oxpid/console.h>
#include <oxpid/keyboard.h>
#include <oxpid/string.h>
#include <oxpid/timer.h>
#include <oxpid/sched.h>
#include <oxpid/mm.h>
#include <oxpid/vfs.h>
#include <oxpid/log.h>
#include <oxpid/io.h>
#include <oxpid/syscall.h>
#include <oxpid/diskfs.h>
#include <oxpid/biz.h>
#include <oxpid/gui.h>

#define MAX_ARGS 10

static char g_cwd[64] = "/";

static void str_copy(char *dst, const char *src, size_t max_len) {
    size_t i = 0;
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static uint32_t parse_u32(const char *s) {
    uint32_t v = 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (uint32_t)(*s - '0');
        s++;
    }
    return v;
}

static int32_t parse_i32(const char *s) {
    int32_t sign = 1;
    if (*s == '-') {
        sign = -1;
        s++;
    }
    return sign * (int32_t)parse_u32(s);
}

static void resolve_path(const char *in, char *out, size_t max_len) {
    size_t i = 0;
    if (in == NULL || in[0] == '\0' || strcmp(in, ".") == 0) {
        str_copy(out, g_cwd, max_len);
        return;
    }
    if (in[0] == '/') {
        str_copy(out, in, max_len);
        return;
    }
    if (strcmp(g_cwd, "/") == 0) {
        out[i++] = '/';
    } else {
        while (g_cwd[i] && i + 1 < max_len) {
            out[i] = g_cwd[i];
            i++;
        }
        if (i + 1 < max_len) {
            out[i++] = '/';
        }
    }
    while (*in && i + 1 < max_len) {
        out[i++] = *in++;
    }
    out[i] = '\0';
}

static int split_args(char *line, char *argv[]) {
    int argc = 0;
    char *p = line;
    while (*p && argc < MAX_ARGS) {
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (!*p) {
            break;
        }
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') {
            p++;
        }
        if (*p) {
            *p++ = '\0';
        }
    }
    return argc;
}

static void join_args(int start, int argc, char *argv[], char *out, size_t max_len) {
    size_t pos = 0;
    for (int i = start; i < argc; i++) {
        const char *s = argv[i];
        while (*s && pos + 2 < max_len) {
            out[pos++] = *s++;
        }
        if (i + 1 < argc && pos + 2 < max_len) {
            out[pos++] = ' ';
        }
    }
    out[pos++] = '\n';
    out[pos] = '\0';
}

static void cmd_calc(int argc, char *argv[]) {
    if (argc < 4) {
        kprintf("usage: calc <a> <+|-|*|/|%%> <b>\n");
        return;
    }
    int32_t a = parse_i32(argv[1]);
    int32_t b = parse_i32(argv[3]);
    char op = argv[2][0];
    switch (op) {
        case '+': kprintf("%d\n", a + b); break;
        case '-': kprintf("%d\n", a - b); break;
        case '*': kprintf("%d\n", a * b); break;
        case '/':
            if (b == 0) { kprintf("calc: division by zero\n"); }
            else { kprintf("%d\n", a / b); }
            break;
        case '%':
            if (b == 0) { kprintf("calc: modulo by zero\n"); }
            else { kprintf("%d\n", a % b); }
            break;
        default:
            kprintf("calc: unsupported operator '%c'\n", op);
            break;
    }
}

static void run_command(char *line) {
    char *argv[MAX_ARGS];
    int argc = split_args(line, argv);
    char path[64];
    char buf[512];

    if (argc == 0) {
        return;
    }

    if (strcmp(argv[0], "help") == 0) {
        kprintf("Unix:  ls [dir]  cd <dir>  pwd  mkdir <dir>  cat <f>  wc <f>\n");
        kprintf("       touch <f>  write <f> <txt>  append <f> <txt>  rm <f>\n");
        kprintf("       echo ...  ps  free  uptime  uname [-a]  date  dmesg\n");
        kprintf("       syscall   sync  load  gui  clear  reboot  poweroff\n");
        kprintf("SMB:   gst <amt> <rate> [inter]   calc <a> <op> <b>\n");
        kprintf("       inv list | add <name> <qty> <inr> | rm <name>\n");
        kprintf("       bill <party> <amt> <gst%%>   bills\n");
    } else if (strcmp(argv[0], "ls") == 0) {
        resolve_path((argc >= 2) ? argv[1] : g_cwd, path, sizeof(path));
        vfs_list(path);
    } else if (strcmp(argv[0], "pwd") == 0) {
        kprintf("%s\n", g_cwd);
    } else if (strcmp(argv[0], "cd") == 0) {
        if (argc < 2 || strcmp(argv[1], "/") == 0 || strcmp(argv[1], "..") == 0) {
            str_copy(g_cwd, "/", sizeof(g_cwd));
        } else {
            resolve_path(argv[1], path, sizeof(path));
            if (vfs_is_dir(path)) {
                str_copy(g_cwd, path, sizeof(g_cwd));
            } else {
                kprintf("cd: %s: No such directory\n", argv[1]);
            }
        }
    } else if (strcmp(argv[0], "mkdir") == 0) {
        if (argc < 2) {
            kprintf("mkdir: missing operand\n");
            return;
        }
        resolve_path(argv[1], path, sizeof(path));
        if (!vfs_mkdir(path)) {
            kprintf("mkdir: cannot create '%s'\n", argv[1]);
        }
    } else if (strcmp(argv[0], "cat") == 0) {
        if (argc < 2) {
            kprintf("cat: missing operand\n");
            return;
        }
        resolve_path(argv[1], path, sizeof(path));
        if (vfs_read(path, buf, sizeof(buf)) < 0) {
            kprintf("cat: %s: No such file\n", argv[1]);
        } else {
            kprintf("%s", buf);
            if (buf[0] != '\0' && buf[strlen(buf) - 1] != '\n') {
                kprintf("\n");
            }
        }
    } else if (strcmp(argv[0], "wc") == 0) {
        if (argc < 2) {
            kprintf("wc: missing operand\n");
            return;
        }
        resolve_path(argv[1], path, sizeof(path));
        int n = vfs_read(path, buf, sizeof(buf));
        if (n < 0) {
            kprintf("wc: %s: No such file\n", argv[1]);
            return;
        }
        uint32_t lines = 0, words = 0;
        bool in_word = false;
        for (int i = 0; i < n; i++) {
            char c = buf[i];
            if (c == '\n') { lines++; }
            if (c == ' ' || c == '\n' || c == '\t') {
                in_word = false;
            } else if (!in_word) {
                in_word = true;
                words++;
            }
        }
        kprintf("%u %u %u %s\n", lines, words, (uint32_t)n, argv[1]);
    } else if (strcmp(argv[0], "touch") == 0) {
        if (argc < 2) { kprintf("touch: missing operand\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        if (!vfs_create(path, "")) {
            kprintf("touch: cannot create '%s'\n", argv[1]);
        }
    } else if (strcmp(argv[0], "write") == 0) {
        if (argc < 3) { kprintf("usage: write <file> <text...>\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        join_args(2, argc, argv, buf, sizeof(buf));
        if (!vfs_write(path, buf)) {
            kprintf("write: cannot write '%s'\n", argv[1]);
        }
    } else if (strcmp(argv[0], "append") == 0) {
        if (argc < 3) { kprintf("usage: append <file> <text...>\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        join_args(2, argc, argv, buf, sizeof(buf));
        if (!vfs_append(path, buf)) {
            kprintf("append: cannot append '%s'\n", argv[1]);
        }
    } else if (strcmp(argv[0], "rm") == 0) {
        if (argc < 2) { kprintf("rm: missing operand\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        if (!vfs_remove(path)) {
            kprintf("rm: cannot remove '%s'\n", argv[1]);
        }
    } else if (strcmp(argv[0], "echo") == 0) {
        for (int i = 1; i < argc; i++) {
            kprintf("%s%s", argv[i], (i + 1 < argc) ? " " : "");
        }
        kprintf("\n");
    } else if (strcmp(argv[0], "uname") == 0) {
        if (argc >= 2 && strcmp(argv[1], "-a") == 0) {
            kprintf("OXPID oxpid 1.0.0-i686 #1 PREEMPT i686 OXPID/OS\n");
        } else {
            kprintf("OXPID\n");
        }
    } else if (strcmp(argv[0], "ps") == 0) {
        sched_dump_tasks();
    } else if (strcmp(argv[0], "free") == 0) {
        if (vfs_read("/proc/meminfo", buf, sizeof(buf)) >= 0) {
            kprintf("%s", buf);
        }
    } else if (strcmp(argv[0], "uptime") == 0) {
        if (vfs_read("/proc/uptime", buf, sizeof(buf)) >= 0) {
            kprintf("up %s", buf);
        }
    } else if (strcmp(argv[0], "date") == 0) {
        if (vfs_read("/proc/rtc", buf, sizeof(buf)) >= 0) {
            kprintf("%s", buf);
        }
    } else if (strcmp(argv[0], "dmesg") == 0) {
        klog_dump();
    } else if (strcmp(argv[0], "syscall") == 0) {
        char ubuf[80];
        const char *msg = "[int 0x80] SYS_write OK\n";
        int32_t pid = sys_call(SYS_getpid, 0, 0, 0);
        int32_t up  = sys_call(SYS_uptime, 0, 0, 0);
        sys_call(SYS_write, 1, (uint32_t)(uintptr_t)msg, (uint32_t)strlen(msg));
        sys_call(SYS_uname, (uint32_t)(uintptr_t)ubuf, 0, 0);
        kprintf("[int 0x80] pid=%d uptime=%d uname=%s\n", pid, up, ubuf);
    } else if (strcmp(argv[0], "sync") == 0) {
        if (diskfs_sync_all()) {
            kprintf("[ OK ] Synced inventory & bills to ATA disk (OXPIDFS)\n");
        } else {
            kprintf("[ERR ] ATA sync failed (is disk attached?)\n");
        }
    } else if (strcmp(argv[0], "load") == 0) {
        if (diskfs_load_all()) {
            kprintf("[ OK ] Loaded snapshot from ATA disk (OXPIDFS)\n");
        } else {
            kprintf("[ERR ] No valid OXPIDFS snapshot found\n");
        }
    } else if (strcmp(argv[0], "gst") == 0) {
        if (argc < 3) {
            kprintf("usage: gst <amount_inr> <rate_percent> [inter]\n");
            return;
        }
        uint32_t amt = parse_u32(argv[1]);
        uint32_t rate = parse_u32(argv[2]);
        uint32_t tax = (amt * rate) / 100u;
        bool inter = (argc >= 4 && strcmp(argv[3], "inter") == 0);
        kprintf("Base: Rs. %u\n", amt);
        if (inter) {
            kprintf("IGST (%u%%): Rs. %u\n", rate, tax);
        } else {
            kprintf("CGST (%u%%): Rs. %u\n", rate / 2u, tax / 2u);
            kprintf("SGST (%u%%): Rs. %u\n", rate / 2u, tax - (tax / 2u));
        }
        kprintf("Total: Rs. %u\n", amt + tax);
    } else if (strcmp(argv[0], "calc") == 0) {
        cmd_calc(argc, argv);
    } else if (strcmp(argv[0], "inv") == 0) {
        if (argc < 2 || strcmp(argv[1], "list") == 0) {
            biz_inv_list();
        } else if (strcmp(argv[1], "add") == 0 && argc >= 5) {
            if (biz_inv_add(argv[2], parse_u32(argv[3]), parse_u32(argv[4]))) {
                kprintf("[ OK ] Stock updated\n");
            } else {
                kprintf("[ERR ] Inventory full or invalid\n");
            }
        } else if (strcmp(argv[1], "rm") == 0 && argc >= 3) {
            if (biz_inv_rm(argv[2])) {
                kprintf("[ OK ] Item removed\n");
            } else {
                kprintf("[ERR ] Item not found\n");
            }
        } else {
            kprintf("usage: inv list | inv add <name> <qty> <inr> | inv rm <name>\n");
        }
    } else if (strcmp(argv[0], "bill") == 0) {
        struct biz_bill b;
        if (argc < 4) {
            kprintf("usage: bill <party> <amount_inr> <gst%%>\n");
            return;
        }
        if (biz_bill_add(argv[1], parse_u32(argv[2]), parse_u32(argv[3]), &b)) {
            kprintf("[ OK ] Invoice #%u (%s): base=%u gst=%u total=%u\n",
                    b.id, b.party, b.base, b.tax, b.total);
        } else {
            kprintf("[ERR ] Ledger full\n");
        }
    } else if (strcmp(argv[0], "bills") == 0) {
        biz_bill_list();
    } else if (strcmp(argv[0], "clear") == 0) {
        vga_clear();
    } else if (strcmp(argv[0], "gui") == 0) {
        kprintf("Starting OXPID OS Desktop (1024x768x32)...\n");
        oxpid_desktop_run();
        vga_init();
        kprintf("Exited desktop.\n");
    } else if (strcmp(argv[0], "reboot") == 0) {
        kprintf("Rebooting...\n");
        outb(0x64, 0xFE);
    } else if (strcmp(argv[0], "poweroff") == 0 || strcmp(argv[0], "halt") == 0) {
        kprintf("System halted.\n");
        /* QEMU ACPI/ISA debug-exit safe halt */
        outw(0x604, 0x2000);
        for (;;) {
            __asm__ volatile ("cli; hlt");
        }
    } else {
        kprintf("-sh: %s: not found\n", argv[0]);
    }
}

void oxpid_sh_run(void) {
    char motd[256];
    char line[128];
    size_t len;

    if (vfs_read("/etc/motd", motd, sizeof(motd)) >= 0) {
        kprintf("\n%s\n", motd);
    }

    for (;;) {
        vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
        kprintf("root@oxpid");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        kprintf(":");
        vga_set_color(VGA_LIGHT_BLUE, VGA_BLACK);
        kprintf("%s", g_cwd);
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        kprintf("# ");

        len = 0;
        for (;;) {
            char c = keyboard_getchar();
            if (c == '\n') {
                kprintf("\n");
                line[len] = '\0';
                break;
            } else if (c == '\b') {
                if (len > 0) {
                    len--;
                    kprintf("\b");
                }
            } else if (c >= 32 && c < 127 && len + 1 < sizeof(line)) {
                line[len++] = c;
                kprintf("%c", c);
            }
        }
        run_command(line);
    }
}
