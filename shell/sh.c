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
#include <oxpid/gui.h>
#include <oxpid/elf.h>

extern void usermode_run_demo(void);
extern const uint8_t hello_elf_start[];
extern const uint8_t hello_elf_end[];
extern const uint8_t sysinfo_elf_start[];
extern const uint8_t sysinfo_elf_end[];

#define MAX_ARGS    10
#define HISTORY_MAX 16
#define ENV_MAX     8

struct env_var {
    bool used;
    char key[24];
    char val[64];
};

static struct env_var g_env[ENV_MAX] = {
    { true, "USER",     "root" },
    { true, "HOSTNAME", "oxpid" },
    { true, "HOME",     "/" },
    { true, "PATH",     "/bin" },
    { true, "OS",       "OXPID OS 1.7" }
};

static const char *env_get(const char *key) {
    for (int i = 0; i < ENV_MAX; i++) {
        if (g_env[i].used && strcmp(g_env[i].key, key) == 0) {
            return g_env[i].val;
        }
    }
    return NULL;
}

static bool env_set(const char *key, const char *val) {
    if (key == NULL || key[0] == '\0') {
        return false;
    }
    int free_idx = -1;
    for (int i = 0; i < ENV_MAX; i++) {
        if (g_env[i].used && strcmp(g_env[i].key, key) == 0) {
            size_t j = 0;
            while (val[j] && j + 1u < sizeof(g_env[i].val)) {
                g_env[i].val[j] = val[j];
                j++;
            }
            g_env[i].val[j] = '\0';
            return true;
        }
        if (!g_env[i].used && free_idx < 0) {
            free_idx = i;
        }
    }
    if (free_idx < 0) {
        return false;
    }
    size_t i = 0;
    while (key[i] && i + 1u < sizeof(g_env[free_idx].key)) {
        g_env[free_idx].key[i] = key[i];
        i++;
    }
    g_env[free_idx].key[i] = '\0';
    size_t j = 0;
    while (val[j] && j + 1u < sizeof(g_env[free_idx].val)) {
        g_env[free_idx].val[j] = val[j];
        j++;
    }
    g_env[free_idx].val[j] = '\0';
    g_env[free_idx].used = true;
    return true;
}

static bool env_unset(const char *key) {
    for (int i = 0; i < ENV_MAX; i++) {
        if (g_env[i].used && strcmp(g_env[i].key, key) == 0) {
            g_env[i].used = false;
            g_env[i].key[0] = '\0';
            g_env[i].val[0] = '\0';
            return true;
        }
    }
    return false;
}

static char   g_cwd[64] = "/";
static char   g_history[HISTORY_MAX][128];
static size_t g_history_count = 0;

static void history_push(const char *line) {
    if (line[0] == '\0') {
        return;
    }
    if (g_history_count > 0 &&
        strcmp(g_history[(g_history_count - 1u) % HISTORY_MAX], line) == 0) {
        return;
    }
    size_t idx = g_history_count % HISTORY_MAX;
    size_t i = 0;
    while (i + 1u < sizeof(g_history[idx]) && line[i] != '\0') {
        g_history[idx][i] = line[i];
        i++;
    }
    g_history[idx][i] = '\0';
    g_history_count++;
}

static bool str_contains(const char *haystack, const char *needle) {
    if (needle[0] == '\0') {
        return true;
    }
    for (size_t i = 0; haystack[i] != '\0'; i++) {
        size_t j = 0;
        while (needle[j] != '\0' && haystack[i + j] == needle[j]) {
            j++;
        }
        if (needle[j] == '\0') {
            return true;
        }
    }
    return false;
}

static int parse_uint(const char *s, int fallback) {
    int val = 0;
    if (s == NULL || s[0] == '\0') {
        return fallback;
    }
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return fallback;
        }
        val = val * 10 + (s[i] - '0');
    }
    return (val > 0) ? val : fallback;
}

static void print_hexdump(const char *data, int n) {
    const char *hex = "0123456789abcdef";
    for (int off = 0; off < n; off += 16) {
        kprintf("%c%c%c%c  ",
                hex[(off >> 12) & 0xF],
                hex[(off >> 8) & 0xF],
                hex[(off >> 4) & 0xF],
                hex[off & 0xF]);
        for (int i = 0; i < 16; i++) {
            if (off + i < n) {
                uint8_t b = (uint8_t)data[off + i];
                kprintf("%c%c ", hex[(b >> 4) & 0xF], hex[b & 0xF]);
            } else {
                kprintf("   ");
            }
            if (i == 7) {
                kprintf(" ");
            }
        }
        kprintf(" |");
        for (int i = 0; i < 16 && off + i < n; i++) {
            uint8_t b = (uint8_t)data[off + i];
            kprintf("%c", (b >= 32 && b < 127) ? (char)b : '.');
        }
        kprintf("|\n");
    }
}

static int parse_int(const char *s, bool *ok) {
    int sign = 1;
    int val = 0;
    size_t i = 0;
    if (s == NULL || s[0] == '\0') {
        *ok = false;
        return 0;
    }
    if (s[0] == '-') {
        sign = -1;
        i = 1;
    }
    if (s[i] == '\0') {
        *ok = false;
        return 0;
    }
    for (; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') {
            *ok = false;
            return 0;
        }
        val = val * 10 + (s[i] - '0');
    }
    *ok = true;
    return val * sign;
}

static void str_copy(char *dst, const char *src, size_t max_len) {
    size_t i = 0;
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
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

static void run_command(char *line) {
    char *argv[MAX_ARGS];
    int argc = split_args(line, argv);
    char path[64];
    char buf[512];

    if (argc == 0) {
        return;
    }

    if (strcmp(argv[0], "help") == 0) {
        kprintf("Files:  ls [dir]  cd <dir>  pwd  mkdir <dir>  cat <f>  wc <f>\n");
        kprintf("        touch <f>  write <f> <txt>  append <f> <txt>  rm <f>\n");
        kprintf("        cp <a> <b>  mv <a> <b>  grep <pat> <f>  head/tail [-n N] <f>\n");
        kprintf("        stat <f>  hexdump <f>  history\n");
        kprintf("System: uname [-a|-r]  whoami  hostname  sleep <ms>  ps  free\n");
        kprintf("        uptime  date  dmesg  syscall  ring3  exec [prog]\n");
        kprintf("Tools:  env  export KEY=VAL  unset KEY  which <cmd>  expr  seq\n");
        kprintf("Disk:   sync  load\n");
        kprintf("UI/Pwr: gui  clear  echo ...  reboot  poweroff\n");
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
    } else if (strcmp(argv[0], "cp") == 0) {
        char dst[64];
        if (argc < 3) { kprintf("usage: cp <src> <dst>\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        resolve_path(argv[2], dst, sizeof(dst));
        int n = vfs_read(path, buf, sizeof(buf) - 1u);
        if (n < 0) {
            kprintf("cp: %s: No such file\n", argv[1]);
            return;
        }
        buf[n] = '\0';
        if (!vfs_write(dst, buf)) {
            kprintf("cp: cannot write '%s'\n", argv[2]);
        }
    } else if (strcmp(argv[0], "mv") == 0) {
        char dst[64];
        if (argc < 3) { kprintf("usage: mv <src> <dst>\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        resolve_path(argv[2], dst, sizeof(dst));
        int n = vfs_read(path, buf, sizeof(buf) - 1u);
        if (n < 0) {
            kprintf("mv: %s: No such file\n", argv[1]);
            return;
        }
        buf[n] = '\0';
        if (!vfs_write(dst, buf) || !vfs_remove(path)) {
            kprintf("mv: cannot move '%s' to '%s'\n", argv[1], argv[2]);
        }
    } else if (strcmp(argv[0], "grep") == 0) {
        if (argc < 3) { kprintf("usage: grep <pattern> <file>\n"); return; }
        resolve_path(argv[2], path, sizeof(path));
        int n = vfs_read(path, buf, sizeof(buf) - 1u);
        if (n < 0) {
            kprintf("grep: %s: No such file\n", argv[2]);
            return;
        }
        buf[n] = '\0';
        char *p = buf;
        while (*p != '\0') {
            char *eol = p;
            while (*eol != '\0' && *eol != '\n') {
                eol++;
            }
            char saved = *eol;
            *eol = '\0';
            if (str_contains(p, argv[1])) {
                kprintf("%s\n", p);
            }
            if (saved == '\0') {
                break;
            }
            p = eol + 1;
        }
    } else if (strcmp(argv[0], "head") == 0 || strcmp(argv[0], "tail") == 0) {
        bool is_tail = (strcmp(argv[0], "tail") == 0);
        int limit = 5;
        int file_arg = 1;
        if (argc >= 4 && strcmp(argv[1], "-n") == 0) {
            limit = parse_uint(argv[2], 5);
            file_arg = 3;
        }
        if (argc <= file_arg) {
            kprintf("usage: %s [-n N] <file>\n", argv[0]);
            return;
        }
        resolve_path(argv[file_arg], path, sizeof(path));
        int n = vfs_read(path, buf, sizeof(buf) - 1u);
        if (n < 0) {
            kprintf("%s: %s: No such file\n", argv[0], argv[file_arg]);
            return;
        }
        buf[n] = '\0';
        int total_lines = 0;
        for (int i = 0; i < n; i++) {
            if (buf[i] == '\n') {
                total_lines++;
            }
        }
        if (n > 0 && buf[n - 1] != '\n') {
            total_lines++;
        }
        int start_line = is_tail ? (total_lines - limit) : 0;
        if (start_line < 0) {
            start_line = 0;
        }
        int end_line = is_tail ? total_lines : limit;
        int cur_line = 0;
        for (int i = 0; i < n; i++) {
            if (cur_line >= start_line && cur_line < end_line) {
                kprintf("%c", buf[i]);
            }
            if (buf[i] == '\n') {
                cur_line++;
            }
        }
        if (n > 0 && buf[n - 1] != '\n' && cur_line >= start_line && cur_line < end_line) {
            kprintf("\n");
        }
    } else if (strcmp(argv[0], "stat") == 0) {
        if (argc < 2) { kprintf("stat: missing operand\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        if (vfs_is_dir(path)) {
            kprintf("  File: %s\n  Type: directory\n", path);
        } else {
            int n = vfs_read(path, buf, sizeof(buf) - 1u);
            if (n < 0) {
                kprintf("stat: %s: No such file or directory\n", argv[1]);
                return;
            }
            kprintf("  File: %s\n  Type: regular file\n  Size: %d bytes\n", path, n);
        }
    } else if (strcmp(argv[0], "hexdump") == 0) {
        if (argc < 2) { kprintf("hexdump: missing operand\n"); return; }
        resolve_path(argv[1], path, sizeof(path));
        int n = vfs_read(path, buf, sizeof(buf) - 1u);
        if (n < 0) {
            kprintf("hexdump: %s: No such file\n", argv[1]);
            return;
        }
        print_hexdump(buf, n);
    } else if (strcmp(argv[0], "history") == 0) {
        size_t start = (g_history_count > HISTORY_MAX) ? (g_history_count - HISTORY_MAX) : 0;
        for (size_t i = start; i < g_history_count; i++) {
            kprintf("%u  %s\n", (uint32_t)(i + 1u), g_history[i % HISTORY_MAX]);
        }
    } else if (strcmp(argv[0], "echo") == 0) {
        int redir_idx = -1;
        bool append_mode = false;
        for (int i = 1; i < argc - 1; i++) {
            if (strcmp(argv[i], ">") == 0) {
                redir_idx = i;
                append_mode = false;
                break;
            } else if (strcmp(argv[i], ">>") == 0) {
                redir_idx = i;
                append_mode = true;
                break;
            }
        }
        int end = (redir_idx > 0) ? redir_idx : argc;
        size_t pos = 0;
        for (int i = 1; i < end; i++) {
            const char *arg = argv[i];
            const char *val = (arg[0] == '$' && arg[1] != '\0') ? env_get(arg + 1) : arg;
            if (val != NULL) {
                while (*val && pos + 2u < sizeof(buf)) {
                    buf[pos++] = *val++;
                }
            }
            if (i + 1 < end && pos + 2u < sizeof(buf)) {
                buf[pos++] = ' ';
            }
        }
        buf[pos++] = '\n';
        buf[pos] = '\0';
        if (redir_idx > 0) {
            resolve_path(argv[redir_idx + 1], path, sizeof(path));
            bool ok = append_mode ? vfs_append(path, buf) : vfs_write(path, buf);
            if (!ok) {
                kprintf("echo: cannot write '%s'\n", argv[redir_idx + 1]);
            }
        } else {
            kprintf("%s", buf);
        }
    } else if (strcmp(argv[0], "which") == 0) {
        if (argc < 2) {
            kprintf("usage: which <cmd>\n");
            return;
        }
        const char *c = argv[1];
        if (strcmp(c, "hello") == 0 || strcmp(c, "/bin/hello") == 0) {
            kprintf("/bin/hello (ELF32)\n");
        } else if (strcmp(c, "sysinfo") == 0 || strcmp(c, "/bin/sysinfo") == 0) {
            kprintf("/bin/sysinfo (ELF32)\n");
        } else if (strcmp(c, "ls") == 0 || strcmp(c, "cd") == 0 || strcmp(c, "pwd") == 0 ||
                   strcmp(c, "cat") == 0 || strcmp(c, "echo") == 0 || strcmp(c, "env") == 0 ||
                   strcmp(c, "export") == 0 || strcmp(c, "unset") == 0 || strcmp(c, "exec") == 0 ||
                   strcmp(c, "grep") == 0 || strcmp(c, "head") == 0 || strcmp(c, "tail") == 0 ||
                   strcmp(c, "cp") == 0 || strcmp(c, "mv") == 0 || strcmp(c, "rm") == 0 ||
                   strcmp(c, "mkdir") == 0 || strcmp(c, "touch") == 0 || strcmp(c, "wc") == 0 ||
                   strcmp(c, "stat") == 0 || strcmp(c, "hexdump") == 0 || strcmp(c, "expr") == 0 ||
                   strcmp(c, "seq") == 0 || strcmp(c, "which") == 0 || strcmp(c, "history") == 0 ||
                   strcmp(c, "uname") == 0 || strcmp(c, "whoami") == 0 || strcmp(c, "hostname") == 0 ||
                   strcmp(c, "sleep") == 0 || strcmp(c, "ps") == 0 || strcmp(c, "free") == 0 ||
                   strcmp(c, "uptime") == 0 || strcmp(c, "date") == 0 || strcmp(c, "dmesg") == 0 ||
                   strcmp(c, "syscall") == 0 || strcmp(c, "ring3") == 0 || strcmp(c, "sync") == 0 ||
                   strcmp(c, "load") == 0 || strcmp(c, "gui") == 0 || strcmp(c, "help") == 0) {
            kprintf("%s: shell builtin\n", c);
        } else {
            kprintf("%s: not found\n", c);
        }
    } else if (strcmp(argv[0], "expr") == 0) {
        if (argc < 4) {
            kprintf("usage: expr <a> <+|-|*|/|%%> <b>\n");
            return;
        }
        bool ok1 = false, ok2 = false;
        int a = parse_int(argv[1], &ok1);
        int b = parse_int(argv[3], &ok2);
        if (!ok1 || !ok2) {
            kprintf("expr: invalid integer\n");
            return;
        }
        char op = argv[2][0];
        if (argv[2][1] != '\0') {
            kprintf("expr: invalid operator '%s'\n", argv[2]);
            return;
        }
        if (op == '+') { kprintf("%d\n", a + b); }
        else if (op == '-') { kprintf("%d\n", a - b); }
        else if (op == '*') { kprintf("%d\n", a * b); }
        else if (op == '/') {
            if (b == 0) { kprintf("expr: division by zero\n"); }
            else { kprintf("%d\n", a / b); }
        } else if (op == '%') {
            if (b == 0) { kprintf("expr: division by zero\n"); }
            else { kprintf("%d\n", a % b); }
        } else {
            kprintf("expr: unknown operator '%c'\n", op);
        }
    } else if (strcmp(argv[0], "seq") == 0) {
        int start = 1, end = 0;
        if (argc == 2) {
            end = parse_uint(argv[1], 0);
        } else if (argc >= 3) {
            start = parse_uint(argv[1], 1);
            end = parse_uint(argv[2], 0);
        } else {
            kprintf("usage: seq [start] <end>\n");
            return;
        }
        if (end < start || (end - start) > 100) {
            kprintf("seq: range out of bounds (max 100)\n");
            return;
        }
        for (int i = start; i <= end; i++) {
            kprintf("%d\n", i);
        }
    } else if (strcmp(argv[0], "env") == 0) {
        for (int i = 0; i < ENV_MAX; i++) {
            if (g_env[i].used) {
                kprintf("%s=%s\n", g_env[i].key, g_env[i].val);
            }
        }
    } else if (strcmp(argv[0], "export") == 0) {
        if (argc < 2) {
            kprintf("usage: export KEY=VALUE\n");
            return;
        }
        char *eq = argv[1];
        while (*eq && *eq != '=') {
            eq++;
        }
        if (*eq != '=' || eq == argv[1]) {
            kprintf("export: expected KEY=VALUE\n");
            return;
        }
        *eq = '\0';
        if (!env_set(argv[1], eq + 1)) {
            kprintf("export: env table full\n");
        }
    } else if (strcmp(argv[0], "unset") == 0) {
        if (argc < 2) {
            kprintf("usage: unset KEY\n");
            return;
        }
        env_unset(argv[1]);
    } else if (strcmp(argv[0], "whoami") == 0) {
        const char *u = env_get("USER");
        kprintf("%s\n", u ? u : "root");
    } else if (strcmp(argv[0], "hostname") == 0) {
        const char *h = env_get("HOSTNAME");
        kprintf("%s\n", h ? h : "oxpid");
    } else if (strcmp(argv[0], "sleep") == 0) {
        if (argc < 2) {
            kprintf("usage: sleep <ms>\n");
            return;
        }
        int ms = parse_uint(argv[1], 0);
        if (ms > 0) {
            sched_sleep_ms((uint32_t)ms);
        }
    } else if (strcmp(argv[0], "uname") == 0) {
        if (argc >= 2 && strcmp(argv[1], "-a") == 0) {
            kprintf("OXPID oxpid 1.0.0-i686 #1 PREEMPT i686 OXPID/OS\n");
        } else if (argc >= 2 && strcmp(argv[1], "-r") == 0) {
            kprintf("1.0.0-i686\n");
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
    } else if (strcmp(argv[0], "ring3") == 0) {
        usermode_run_demo();
    } else if (strcmp(argv[0], "exec") == 0) {
        const char *prog = (argc >= 2) ? argv[1] : "";
        if (prog[0] == '\0') {
            kprintf("available ELF32 binaries: /bin/hello  /bin/sysinfo\n");
        } else if (strcmp(prog, "hello") == 0 || strcmp(prog, "/bin/hello") == 0) {
            uint32_t sz = (uint32_t)(hello_elf_end - hello_elf_start);
            elf_load_and_run(hello_elf_start, sz);
        } else if (strcmp(prog, "sysinfo") == 0 || strcmp(prog, "/bin/sysinfo") == 0) {
            uint32_t sz = (uint32_t)(sysinfo_elf_end - sysinfo_elf_start);
            elf_load_and_run(sysinfo_elf_start, sz);
        } else {
            kprintf("exec: %s: No such ELF32 binary (/bin/hello, /bin/sysinfo)\n", prog);
        }
    } else if (strcmp(argv[0], "sync") == 0) {
        if (diskfs_sync_all()) {
            kprintf("[ OK ] Synced VFS to ATA disk (OXPIDFS)\n");
        } else {
            kprintf("[ERR ] ATA sync failed (is disk attached?)\n");
        }
    } else if (strcmp(argv[0], "load") == 0) {
        if (diskfs_load_all()) {
            kprintf("[ OK ] Restored VFS from ATA disk (OXPIDFS)\n");
        } else {
            kprintf("[ERR ] No valid OXPIDFS snapshot found\n");
        }
    } else if (strcmp(argv[0], "clear") == 0) {
        vga_clear();
    } else if (strcmp(argv[0], "gui") == 0) {
        kprintf("Starting OXPID OS Desktop (%ux%ux32)...\n", g_fb_width, g_fb_height);
        oxpid_desktop_run();
        vga_init();
        kprintf("Exited desktop.\n");
    } else if (strcmp(argv[0], "reboot") == 0) {
        kprintf("Rebooting...\n");
        outb(0x64, 0xFE);
    } else if (strcmp(argv[0], "poweroff") == 0 || strcmp(argv[0], "halt") == 0) {
        kprintf("System halted.\n");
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
        history_push(line);
        run_command(line);
    }
}
