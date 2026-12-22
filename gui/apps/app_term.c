#include "../gui_internal.h"
#include <oxpid/vfs.h>
#include <oxpid/sched.h>
#include <oxpid/diskfs.h>
#include <oxpid/log.h>
#include <oxpid/timer.h>
#include <oxpid/string.h>

#define TERM_BUF_LEN 4096
static char   g_term_out[TERM_BUF_LEN];
static size_t g_term_out_len = 0;
static char   g_term_in[96];
static size_t g_term_in_len = 0;
static char   g_term_cwd[64] = "/";
static char   g_term_tmp[1024];

#define TERM_CHIP_COUNT 7
static const char *g_term_chips[TERM_CHIP_COUNT] = {
    "help", "ls", "ps", "free", "uname", "dmesg", "clear"
};

static void term_resolve(const char *in, char *out, size_t max_len) {
    size_t i = 0;
    if (in == NULL || in[0] == '\0' || strcmp(in, ".") == 0) {
        while (g_term_cwd[i] && i + 1u < max_len) { out[i] = g_term_cwd[i]; i++; }
        out[i] = '\0';
        return;
    }
    if (in[0] == '/') {
        while (in[i] && i + 1u < max_len) { out[i] = in[i]; i++; }
        out[i] = '\0';
        return;
    }
    if (strcmp(g_term_cwd, "/") == 0) {
        out[i++] = '/';
    } else {
        while (g_term_cwd[i] && i + 1u < max_len) { out[i] = g_term_cwd[i]; i++; }
        if (i + 1u < max_len) out[i++] = '/';
    }
    while (*in && i + 1u < max_len) { out[i++] = *in++; }
    out[i] = '\0';
}

static void term_append(const char *s) {
    while (*s) {
        if (*s == '\r') { s++; continue; }
        if (g_term_out_len + 1u >= TERM_BUF_LEN) {
            size_t drop = TERM_BUF_LEN / 2u;
            for (size_t i = drop; i < g_term_out_len; i++) {
                g_term_out[i - drop] = g_term_out[i];
            }
            g_term_out_len -= drop;
        }
        g_term_out[g_term_out_len++] = *s++;
    }
    g_term_out[g_term_out_len] = '\0';
}

void app_term_init(void) {
    g_term_out_len = 0;
    g_term_out[0] = '\0';
    g_term_in_len = 0;
    g_term_in[0] = '\0';
    str_cpy(g_term_cwd, "/");
    term_append("OXPID OS 1.8 Terminal (i686 bare-metal)\n");
    term_append("Type 'help' or click a command pill above.\n\n");
}

static void term_exec(const char *raw_cmd) {
    char cmd_copy[96];
    char *argv[8];
    int argc = 0;
    char buf[512];
    char path[64];

    size_t k = 0;
    while (raw_cmd[k] && k + 1u < sizeof(cmd_copy)) { cmd_copy[k] = raw_cmd[k]; k++; }
    cmd_copy[k] = '\0';

    term_append("root@oxpid:");
    term_append(g_term_cwd);
    term_append("# ");
    term_append(raw_cmd);
    term_append("\n");

    char *p = cmd_copy;
    while (*p && argc < 8) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) *p++ = '\0';
    }
    if (argc == 0) return;

    if (strcmp(argv[0], "help") == 0) {
        term_append("Files:  ls [d]  cd <d>  pwd  cat <f>  touch <f>  write <f> <t>  rm <f>\n");
        term_append("Apps:   calc  notes  clock  settings  logs\n");
        term_append("System: uname  uptime  ps  free  date  dmesg  sync  theme  clear  exit\n");
    } else if (strcmp(argv[0], "uname") == 0) {
        term_append("OXPID oxpid 1.0.0-i686 bare-metal (ELF32 + Ring 3 + Desktop 2.0)\n");
    } else if (strcmp(argv[0], "pwd") == 0) {
        term_append(g_term_cwd); term_append("\n");
    } else if (strcmp(argv[0], "cd") == 0) {
        if (argc < 2 || strcmp(argv[1], "/") == 0 || strcmp(argv[1], "..") == 0) {
            str_cpy(g_term_cwd, "/");
        } else {
            term_resolve(argv[1], path, sizeof(path));
            if (vfs_is_dir(path)) str_cpy(g_term_cwd, path);
            else term_append("cd: no such directory\n");
        }
    } else if (strcmp(argv[0], "ls") == 0) {
        term_resolve((argc >= 2) ? argv[1] : g_term_cwd, path, sizeof(path));
        if (vfs_list_to_buf(path, buf, sizeof(buf)) >= 0) term_append(buf[0] ? buf : "(empty)\n");
        else term_append("ls: no such directory\n");
    } else if (strcmp(argv[0], "cat") == 0 && argc >= 2) {
        term_resolve(argv[1], path, sizeof(path));
        int n = vfs_read(path, buf, sizeof(buf) - 1u);
        if (n < 0) term_append("cat: no such file\n");
        else { buf[n] = '\0'; term_append(buf); if (n > 0 && buf[n - 1] != '\n') term_append("\n"); }
    } else if (strcmp(argv[0], "echo") == 0) {
        for (int i = 1; i < argc; i++) {
            term_append(argv[i]);
            if (i + 1 < argc) term_append(" ");
        }
        term_append("\n");
    } else if (strcmp(argv[0], "touch") == 0 && argc >= 2) {
        term_resolve(argv[1], path, sizeof(path));
        if (!vfs_create(path, "")) term_append("touch: failed\n");
        app_files_refresh();
    } else if (strcmp(argv[0], "write") == 0 && argc >= 3) {
        term_resolve(argv[1], path, sizeof(path));
        size_t pos = 0;
        for (int i = 2; i < argc; i++) {
            const char *s = argv[i];
            while (*s && pos + 2u < sizeof(buf)) buf[pos++] = *s++;
            if (i + 1 < argc && pos + 2u < sizeof(buf)) buf[pos++] = ' ';
        }
        buf[pos++] = '\n'; buf[pos] = '\0';
        if (!vfs_write(path, buf)) term_append("write: failed\n");
        app_files_refresh();
    } else if (strcmp(argv[0], "rm") == 0 && argc >= 2) {
        term_resolve(argv[1], path, sizeof(path));
        if (!vfs_remove(path)) term_append("rm: failed\n");
        app_files_refresh();
    } else if (strcmp(argv[0], "uptime") == 0) {
        if (vfs_read("/proc/uptime", buf, sizeof(buf)) >= 0) { term_append("up "); term_append(buf); }
    } else if (strcmp(argv[0], "ps") == 0) {
        struct task_info ti[MAX_TASKS];
        size_t n = sched_snapshot(ti, MAX_TASKS);
        char num[16];
        for (size_t i = 0; i < n; i++) {
            term_append("PID "); uint_to_str(ti[i].pid, num); term_append(num);
            term_append(ti[i].state == TASK_RUNNING ? "  R  " : "  S  ");
            term_append(ti[i].name); term_append("  ticks=");
            uint_to_str(ti[i].cpu_ticks, num); term_append(num); term_append("\n");
        }
    } else if (strcmp(argv[0], "free") == 0) {
        if (vfs_read("/proc/meminfo", buf, sizeof(buf)) >= 0) term_append(buf);
    } else if (strcmp(argv[0], "date") == 0) {
        if (vfs_read("/proc/rtc", buf, sizeof(buf)) >= 0) term_append(buf);
    } else if (strcmp(argv[0], "dmesg") == 0) {
        klog_read(g_term_tmp, sizeof(g_term_tmp));
        term_append(g_term_tmp); term_append("\n");
    } else if (strcmp(argv[0], "sync") == 0) {
        term_append(diskfs_sync_all() ? "[ OK ] Synced VFS to ATA disk.\n" : "sync failed.\n");
    } else if (strcmp(argv[0], "theme") == 0) {
        gui_toggle_theme();
        term_append("Switched theme.\n");
    } else if (strcmp(argv[0], "calc") == 0)     { gui_open_app(APP_CALC); }
    else if (strcmp(argv[0], "notes") == 0)      { gui_open_app(APP_NOTES); }
    else if (strcmp(argv[0], "clock") == 0)      { gui_open_app(APP_CLOCK); }
    else if (strcmp(argv[0], "settings") == 0)   { gui_open_app(APP_SETTINGS); }
    else if (strcmp(argv[0], "logs") == 0)       { gui_open_app(APP_LOGS); }
    else if (strcmp(argv[0], "clear") == 0) {
        g_term_out_len = 0; g_term_out[0] = '\0';
    } else if (strcmp(argv[0], "exit") == 0) {
        g_desktop_running = false;
    } else {
        term_append("sh: command not found: "); term_append(argv[0]); term_append("\n");
    }
}

void app_term_draw(const struct gui_win *w, bool focused, int32_t mx, int32_t my) {
    int32_t tx = w->x + 10;
    int32_t ty = w->y + TITLE_H + 6;
    int32_t tw = w->w - 20;
    int32_t th = w->h - TITLE_H - 16;

    int32_t px = tx;
    for (int i = 0; i < TERM_CHIP_COUNT; i++) {
        int32_t bw = text_width(g_term_chips[i], 1) + 18;
        if (px + bw > tx + tw) break;
        bool hov = (mx >= px && mx <= px + bw && my >= ty && my <= ty + 22);
        fill_round_rect(px, ty, bw, 22, 6, hov ? g_theme->accent_soft : g_theme->card_bg, 255);
        draw_round_rect_border(px, ty, bw, 22, 6, hov ? g_theme->accent : g_theme->border, 190);
        draw_text_centered(px + bw / 2, ty + 7, g_term_chips[i], hov ? g_theme->accent : g_theme->text_muted, 1);
        px += bw + 6;
    }

    int32_t cy = ty + 28;
    int32_t ch = th - 28;
    fill_round_rect(tx, cy, tw, ch, 8, 0x0A0F1Cu, 255);
    draw_round_rect_border(tx, cy, tw, ch, 8, focused ? g_theme->accent : 0x1E293Bu, focused ? 140 : 255);

    draw_text_tail(tx + 12, cy + 10, tw - 24, ch - 38, g_term_out, 0xE2E8F0u, false);

    int32_t iy = cy + ch - 26;
    fill_rect(tx + 1, iy - 4, tw - 2, 1, 0x1E293Bu);
    draw_text(tx + 12, iy + 4, "root@oxpid:", 0x4ADE80u, 1);
    int32_t ix = tx + 12 + text_width("root@oxpid:", 1);
    draw_text(ix, iy + 4, g_term_cwd, 0x38BDF8u, 1);
    ix += text_width(g_term_cwd, 1);
    draw_text(ix, iy + 4, "# ", 0x4ADE80u, 1);
    ix += 16;
    draw_text_trunc(ix, iy + 4, (tx + tw - 18 - ix) / 8, g_term_in, 0xF8FAFCu);

    if (focused && ((timer_ticks() / 50u) & 1u) == 0u) {
        int32_t cur_x = ix + (int32_t)g_term_in_len * 8;
        if (cur_x + 7 < tx + tw - 10) fill_rect(cur_x, iy + 3, 7, 10, 0x38BDF8u);
    }
}

void app_term_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t tx = w->x + 10;
    int32_t ty = w->y + TITLE_H + 6;
    int32_t px = tx;
    for (int i = 0; i < TERM_CHIP_COUNT; i++) {
        int32_t bw = text_width(g_term_chips[i], 1) + 18;
        if (mx >= px && mx <= px + bw && my >= ty && my <= ty + 22) {
            term_exec(g_term_chips[i]);
            return;
        }
        px += bw + 6;
    }
}

void app_term_key(char kc) {
    if (kc == '\n' || kc == '\r') {
        g_term_in[g_term_in_len] = '\0';
        term_exec(g_term_in);
        g_term_in_len = 0;
        g_term_in[0] = '\0';
    } else if (kc == '\b' && g_term_in_len > 0) {
        g_term_in[--g_term_in_len] = '\0';
    } else if (kc >= 32 && kc < 127 && g_term_in_len + 1u < sizeof(g_term_in)) {
        g_term_in[g_term_in_len++] = kc;
        g_term_in[g_term_in_len] = '\0';
    }
}
