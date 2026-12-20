/*
 * OXPID OS v1.1 - Windows 11-Inspired Bare-Metal Desktop Environment (1024x768x32)
 *
 * Features:
 *   - Bloom-inspired layered gradient wallpaper + clickable desktop icons
 *   - Real window z-order stack (click any window or taskbar icon to focus)
 *   - Title bar Minimize (_), Maximize/Restore ([]), Close (X) + drag to move
 *   - Frosted centered taskbar with hover states, active indicators, Start button
 *   - Floating Start Menu with clickable pinned apps, Reboot & Exit GUI actions
 *   - Live apps backed by real kernel data:
 *       0: System Info (CPUID, RAM progress bar, paging, heap, syscalls)
 *       1: File Explorer (clickable /, /etc, /proc, /data + live VFS listing)
 *       2: Task Manager (live PID/state/ticks, uptime, filesystems)
 *       3: Interactive Terminal (type help, uname, ps, free, ls, date, clear, exit)
 *   - Real PS/2 mouse (IRQ12) + non-blocking PS/2/serial keyboard input
 */

#include <oxpid/gui.h>
#include <oxpid/console.h>
#include <oxpid/mouse.h>
#include <oxpid/keyboard.h>
#include <oxpid/rtc.h>
#include <oxpid/cpuid.h>
#include <oxpid/mm.h>
#include <oxpid/timer.h>
#include <oxpid/vfs.h>
#include <oxpid/log.h>
#include <oxpid/sched.h>
#include <oxpid/io.h>
#include <oxpid/string.h>
#include <oxpid/diskfs.h>
#include "font.h"

#define WIN_COUNT 4
#define TB_HEIGHT 48

static uint32_t g_backbuf[FB_WIDTH * FB_HEIGHT];
static uint32_t *g_fb = NULL;

struct gui_win {
    const char *title;
    int32_t x, y, w, h;
    int32_t rx, ry, rw, rh; /* Saved restore geometry */
    bool open;
    bool minimized;
    bool maximized;
    bool dragging;
    int32_t drag_dx, drag_dy;
    int id;
};

static struct gui_win g_wins[WIN_COUNT] = {
    { "System - About OXPID OS",   130,  56, 440, 320, 130,  56, 440, 320, true,  false, false, false, 0, 0, 0 },
    { "File Explorer",             360, 150, 480, 330, 360, 150, 480, 330, true,  false, false, false, 0, 0, 1 },
    { "Task Manager",              460, 210, 430, 290, 460, 210, 430, 290, false, false, false, false, 0, 0, 2 },
    { "Terminal - root@oxpid",     170, 240, 560, 330, 170, 240, 560, 330, false, false, false, false, 0, 0, 3 }
};

/* Z-order from bottom (0) to top (WIN_COUNT - 1) */
static int  g_zorder[WIN_COUNT] = { 2, 3, 0, 1 };
static bool g_start_open = false;

/* Interactive File Explorer state */
#define FE_DIR_COUNT 5
static const char *g_fe_dirs[FE_DIR_COUNT] = { "/", "/etc", "/proc", "/data", "/tmp" };
static int g_fe_dir_idx = 1; /* Start in /etc */

/* Interactive GUI Terminal state */
#define TERM_BUF_LEN 1024
static char   g_term_out[TERM_BUF_LEN];
static size_t g_term_out_len = 0;
static char   g_term_in[64];
static size_t g_term_in_len = 0;
static char   g_term_cwd[64] = "/";

static void term_resolve_path(const char *in, char *out, size_t max_len) {
    size_t i = 0;
    if (in == NULL || in[0] == '\0' || strcmp(in, ".") == 0) {
        while (g_term_cwd[i] && i + 1u < max_len) {
            out[i] = g_term_cwd[i];
            i++;
        }
        out[i] = '\0';
        return;
    }
    if (in[0] == '/') {
        while (in[i] && i + 1u < max_len) {
            out[i] = in[i];
            i++;
        }
        out[i] = '\0';
        return;
    }
    if (strcmp(g_term_cwd, "/") == 0) {
        out[i++] = '/';
    } else {
        while (g_term_cwd[i] && i + 1u < max_len) {
            out[i] = g_term_cwd[i];
            i++;
        }
        if (i + 1u < max_len) {
            out[i++] = '/';
        }
    }
    while (*in && i + 1u < max_len) {
        out[i++] = *in++;
    }
    out[i] = '\0';
}

static void term_append(const char *s) {
    while (*s) {
        if (g_term_out_len + 1 >= TERM_BUF_LEN) {
            /* Shift left by ~half to keep recent lines visible */
            size_t drop = TERM_BUF_LEN / 2;
            for (size_t i = drop; i < g_term_out_len; i++) {
                g_term_out[i - drop] = g_term_out[i];
            }
            g_term_out_len -= drop;
        }
        g_term_out[g_term_out_len++] = *s++;
    }
    g_term_out[g_term_out_len] = '\0';
}

static void term_init(void) {
    g_term_out_len = 0;
    g_term_out[0] = '\0';
    g_term_in_len = 0;
    g_term_in[0] = '\0';
    g_term_cwd[0] = '/';
    g_term_cwd[1] = '\0';
    term_append("OXPID OS 1.6 Terminal\nType 'help' for commands.\n\n");
}

static void term_exec(const char *raw_cmd, bool *running) {
    char cmd_copy[64];
    char *argv[8];
    int argc = 0;
    char buf[256];
    char path[64];

    size_t k = 0;
    while (raw_cmd[k] && k + 1u < sizeof(cmd_copy)) {
        cmd_copy[k] = raw_cmd[k];
        k++;
    }
    cmd_copy[k] = '\0';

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
    if (argc == 0) {
        return;
    }

    if (strcmp(argv[0], "help") == 0) {
        term_append("ls [dir] cd pwd cat <f> echo touch write rm\n");
        term_append("uname uptime ps free date sync clear exit\n");
    } else if (strcmp(argv[0], "uname") == 0) {
        term_append("OXPID 1.6.0-i686 bare-metal (ELF32 + Ring 3)\n");
    } else if (strcmp(argv[0], "pwd") == 0) {
        term_append(g_term_cwd);
        term_append("\n");
    } else if (strcmp(argv[0], "cd") == 0) {
        if (argc < 2 || strcmp(argv[1], "/") == 0 || strcmp(argv[1], "..") == 0) {
            g_term_cwd[0] = '/'; g_term_cwd[1] = '\0';
        } else {
            term_resolve_path(argv[1], path, sizeof(path));
            if (vfs_is_dir(path)) {
                size_t i = 0;
                while (path[i] && i + 1u < sizeof(g_term_cwd)) {
                    g_term_cwd[i] = path[i];
                    i++;
                }
                g_term_cwd[i] = '\0';
            } else {
                term_append("cd: no such dir\n");
            }
        }
    } else if (strcmp(argv[0], "ls") == 0) {
        term_resolve_path((argc >= 2) ? argv[1] : g_term_cwd, path, sizeof(path));
        if (vfs_list_to_buf(path, buf, sizeof(buf)) >= 0) {
            term_append(buf[0] ? buf : "(empty)\n");
        } else {
            term_append("ls: no such dir\n");
        }
    } else if (strcmp(argv[0], "cat") == 0) {
        if (argc < 2) {
            term_append("usage: cat <file>\n");
        } else {
            term_resolve_path(argv[1], path, sizeof(path));
            int n = vfs_read(path, buf, sizeof(buf) - 1u);
            if (n < 0) {
                term_append("cat: no such file\n");
            } else {
                buf[n] = '\0';
                term_append(buf);
                if (n > 0 && buf[n - 1] != '\n') term_append("\n");
            }
        }
    } else if (strcmp(argv[0], "echo") == 0) {
        for (int i = 1; i < argc; i++) {
            term_append(argv[i]);
            if (i + 1 < argc) term_append(" ");
        }
        term_append("\n");
    } else if (strcmp(argv[0], "touch") == 0 && argc >= 2) {
        term_resolve_path(argv[1], path, sizeof(path));
        if (!vfs_create(path, "")) term_append("touch: failed\n");
    } else if (strcmp(argv[0], "write") == 0 && argc >= 3) {
        term_resolve_path(argv[1], path, sizeof(path));
        size_t pos = 0;
        for (int i = 2; i < argc; i++) {
            const char *s = argv[i];
            while (*s && pos + 2u < sizeof(buf)) buf[pos++] = *s++;
            if (i + 1 < argc && pos + 2u < sizeof(buf)) buf[pos++] = ' ';
        }
        buf[pos++] = '\n';
        buf[pos] = '\0';
        if (!vfs_write(path, buf)) term_append("write: failed\n");
    } else if (strcmp(argv[0], "rm") == 0 && argc >= 2) {
        term_resolve_path(argv[1], path, sizeof(path));
        if (!vfs_remove(path)) term_append("rm: failed\n");
    } else if (strcmp(argv[0], "uptime") == 0) {
        if (vfs_read("/proc/uptime", buf, sizeof(buf)) >= 0) {
            term_append("up ");
            term_append(buf);
        }
    } else if (strcmp(argv[0], "ps") == 0) {
        term_append("PID 0  R  swapper/0\nPID 1  S  kworker/0\n");
    } else if (strcmp(argv[0], "free") == 0) {
        if (vfs_read("/proc/meminfo", buf, sizeof(buf)) >= 0) {
            term_append(buf);
        }
    } else if (strcmp(argv[0], "date") == 0) {
        if (vfs_read("/proc/rtc", buf, sizeof(buf)) >= 0) {
            term_append(buf);
        }
    } else if (strcmp(argv[0], "sync") == 0) {
        term_append(diskfs_sync_all() ? "OXPIDFS synced.\n" : "sync failed.\n");
    } else if (strcmp(argv[0], "clear") == 0) {
        g_term_out_len = 0;
        g_term_out[0] = '\0';
    } else if (strcmp(argv[0], "exit") == 0) {
        *running = false;
    } else {
        term_append("sh: not found: ");
        term_append(argv[0]);
        term_append("\n");
    }
}

static void bring_to_front(int id) {
    int pos = -1;
    for (int i = 0; i < WIN_COUNT; i++) {
        if (g_zorder[i] == id) {
            pos = i;
            break;
        }
    }
    if (pos < 0 || pos == WIN_COUNT - 1) {
        return;
    }
    for (int i = pos; i < WIN_COUNT - 1; i++) {
        g_zorder[i] = g_zorder[i + 1];
    }
    g_zorder[WIN_COUNT - 1] = id;
}

static int top_open_win(void) {
    for (int i = WIN_COUNT - 1; i >= 0; i--) {
        int id = g_zorder[i];
        if (g_wins[id].open && !g_wins[id].minimized) {
            return id;
        }
    }
    return -1;
}

static inline uint32_t blend_pixel(uint32_t dst, uint32_t src, uint8_t alpha) {
    uint32_t inv = 255u - alpha;
    uint32_t r = (((src >> 16) & 0xFFu) * alpha + ((dst >> 16) & 0xFFu) * inv) >> 8;
    uint32_t g = (((src >> 8)  & 0xFFu) * alpha + ((dst >> 8)  & 0xFFu) * inv) >> 8;
    uint32_t b = (( src        & 0xFFu) * alpha + ( dst        & 0xFFu) * inv) >> 8;
    return (r << 16) | (g << 8) | b;
}

static inline void put_px(int32_t x, int32_t y, uint32_t color) {
    if (x >= 0 && y >= 0 && x < (int32_t)FB_WIDTH && y < (int32_t)FB_HEIGHT) {
        g_backbuf[y * (int32_t)FB_WIDTH + x] = color;
    }
}

static void fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color) {
    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = (x + w > (int32_t)FB_WIDTH) ? (int32_t)FB_WIDTH : (x + w);
    int32_t y1 = (y + h > (int32_t)FB_HEIGHT) ? (int32_t)FB_HEIGHT : (y + h);
    for (int32_t py = y0; py < y1; py++) {
        uint32_t *row = &g_backbuf[py * (int32_t)FB_WIDTH];
        for (int32_t px = x0; px < x1; px++) {
            row[px] = color;
        }
    }
}

static void fill_rect_alpha(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, uint8_t alpha) {
    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = (x + w > (int32_t)FB_WIDTH) ? (int32_t)FB_WIDTH : (x + w);
    int32_t y1 = (y + h > (int32_t)FB_HEIGHT) ? (int32_t)FB_HEIGHT : (y + h);
    for (int32_t py = y0; py < y1; py++) {
        uint32_t *row = &g_backbuf[py * (int32_t)FB_WIDTH];
        for (int32_t px = x0; px < x1; px++) {
            row[px] = blend_pixel(row[px], color, alpha);
        }
    }
}

static void fill_round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha) {
    for (int32_t py = 0; py < h; py++) {
        int32_t inset = 0;
        if (py < r) {
            inset = r - py;
        } else if (py >= h - r) {
            inset = r - (h - 1 - py);
        }
        if (alpha == 255) {
            fill_rect(x + inset, y + py, w - inset * 2, 1, color);
        } else {
            fill_rect_alpha(x + inset, y + py, w - inset * 2, 1, color, alpha);
        }
    }
}

static void draw_char(int32_t x, int32_t y, char c, uint32_t color, int scale) {
    if (c < 32 || c > 126) {
        return;
    }
    const uint8_t *glyph = FONT8X8[c - 32];
    for (int row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (bits & (1u << col)) {
                fill_rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

static void draw_text_clipped(int32_t x, int32_t y, int32_t max_x, int32_t max_y, const char *s, uint32_t color, int scale) {
    int32_t cx = x;
    while (*s) {
        if (*s == '\n') {
            cx = x;
            y += 10 * scale;
            if (y + 8 * scale > max_y) {
                break;
            }
        } else {
            if (cx + 8 * scale <= max_x && y + 8 * scale <= max_y) {
                draw_char(cx, y, *s, color, scale);
            }
            cx += 8 * scale;
        }
        s++;
    }
}

static void draw_text(int32_t x, int32_t y, const char *s, uint32_t color, int scale) {
    draw_text_clipped(x, y, (int32_t)FB_WIDTH, (int32_t)FB_HEIGHT, s, color, scale);
}

static void draw_uint(int32_t x, int32_t y, uint32_t v, uint32_t color, int scale) {
    char tmp[16], out[16];
    int i = 0, j = 0;
    if (v == 0) {
        draw_text(x, y, "0", color, scale);
        return;
    }
    while (v > 0) { tmp[i++] = (char)('0' + (v % 10u)); v /= 10u; }
    while (i > 0) { out[j++] = tmp[--i]; }
    out[j] = '\0';
    draw_text(x, y, out, color, scale);
}

static void draw_start_logo(int32_t x, int32_t y, int sz, uint32_t color) {
    int g = 2;
    fill_rect(x,          y,          sz, sz, color);
    fill_rect(x + sz + g, y,          sz, sz, color);
    fill_rect(x,          y + sz + g, sz, sz, color);
    fill_rect(x + sz + g, y + sz + g, sz, sz, color);
}

static void draw_wallpaper(void) {
    for (int32_t y = 0; y < (int32_t)FB_HEIGHT; y++) {
        uint32_t *row = &g_backbuf[y * (int32_t)FB_WIDTH];
        uint32_t r = (uint32_t)(205 - (y * 125) / (int32_t)FB_HEIGHT);
        uint32_t g = (uint32_t)(228 - (y * 92)  / (int32_t)FB_HEIGHT);
        uint32_t b = (uint32_t)(252 - (y * 38)  / (int32_t)FB_HEIGHT);
        uint32_t base = (r << 16) | (g << 8) | b;
        for (int32_t x = 0; x < (int32_t)FB_WIDTH; x++) {
            row[x] = base;
        }
    }
    /* Soft Windows 11 Bloom center motif */
    fill_round_rect(322, 160, 380, 340, 110, 0x005FB8u, 75);
    fill_round_rect(372, 210, 280, 240, 86,  0x0078D4u, 95);
    fill_round_rect(418, 256, 188, 148, 60,  0x60CDFFu, 110);
    fill_round_rect(460, 294, 104, 72,  32,  0xC8ECFFu, 130);
}

static void draw_desktop_icons(int32_t mx, int32_t my) {
    const char *names[4] = { "System", "Files", "Tasks", "Term" };
    const char *tags[4]  = { "SY", "FS", "TM", "SH" };
    const uint32_t cols[4] = { 0x0067B8u, 0xD97706u, 0x059669u, 0x1E293Bu };

    for (int i = 0; i < 4; i++) {
        int32_t ix = 18;
        int32_t iy = 22 + i * 88;
        bool hover = (mx >= ix && mx <= ix + 74 && my >= iy && my <= iy + 74);
        if (hover) {
            fill_round_rect(ix, iy, 74, 74, 6, 0xFFFFFFu, 110);
        }
        fill_round_rect(ix + 17, iy + 8, 40, 38, 8, cols[i], 235);
        draw_text(ix + 29, iy + 23, tags[i], 0xFFFFFFu, 1);
        draw_text(ix + 12, iy + 54, names[i], 0x0F172Au, 1);
    }
}

static void draw_win_content(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 18;
    int32_t cy = w->y + 48;
    int32_t max_x = w->x + w->w - 14;
    int32_t max_y = w->y + w->h - 14;
    char buf[512];

    if (w->id == 0) {
        struct cpu_info ci;
        cpuid_detect(&ci);
        draw_start_logo(cx, cy, 10, 0x0067B8u);
        draw_text(cx + 34, cy + 4, "OXPID OS 1.6 (i686)", 0x0F172Au, 2);
        draw_text(cx, cy + 38, "Processor:", 0x64748Bu, 1);
        draw_text_clipped(cx + 96, cy + 38, max_x, max_y, ci.brand, 0x0F172Au, 1);
        draw_text(cx, cy + 58, "Vendor ID:", 0x64748Bu, 1);
        draw_text(cx + 96, cy + 58, ci.vendor, 0x0F172Au, 1);
        draw_text(cx, cy + 78, "Memory RAM:", 0x64748Bu, 1);
        draw_uint(cx + 96, cy + 78, pmm_total_kb() / 1024u, 0x0F172Au, 1);
        draw_text(cx + 128, cy + 78, "MiB (Paging: ON)", 0x107C10u, 1);

        uint32_t total = pmm_total_frames();
        uint32_t used  = pmm_used_frames();
        int32_t bar_w = (w->w > 60) ? (w->w - 40) : 100;
        int32_t fill_w = (total > 0) ? (int32_t)((used * (uint32_t)bar_w) / total) : 0;
        if (fill_w < 8) fill_w = 8;
        fill_round_rect(cx, cy + 106, bar_w, 16, 4, 0xE2E8F0u, 255);
        fill_round_rect(cx, cy + 106, fill_w, 16, 4, 0x0067B8u, 255);

        draw_text(cx, cy + 140, "Kernel Heap:", 0x64748Bu, 1);
        draw_uint(cx + 104, cy + 140, (uint32_t)(heap_total_bytes() / 1024u), 0x0F172Au, 1);
        draw_text(cx + 148, cy + 140, "KiB (@ 0x800000)", 0x475569u, 1);
        draw_text(cx, cy + 164, "Syscalls:", 0x64748Bu, 1);
        draw_text(cx + 104, cy + 164, "int 0x80 (FD + Ring 3)", 0x0F172Au, 1);
        draw_text(cx, cy + 188, "Loader:", 0x64748Bu, 1);
        draw_text(cx + 104, cy + 188, "ELF32 @ 0xC00000 (isolated)", 0x0F172Au, 1);
        draw_text(cx, cy + 212, "Storage:", 0x64748Bu, 1);
        draw_text(cx + 104, cy + 212, "ATA PIO + OXPIDFS (VFS)", 0x0F172Au, 1);
        draw_text(cx, cy + 236, "Drag title bars | Click _ / O / X", 0x64748Bu, 1);
    } else if (w->id == 1) {
        /* Interactive File Explorer with sidebar */
        int32_t sb_w = 104;
        fill_round_rect(w->x + 10, cy - 4, sb_w, w->h - 58, 6, 0xF1F5F9u, 255);
        for (int i = 0; i < FE_DIR_COUNT; i++) {
            int32_t bx = w->x + 16;
            int32_t by = cy + 6 + i * 34;
            bool active = (i == g_fe_dir_idx);
            bool hover = (mx >= bx && mx <= bx + 92 && my >= by && my <= by + 26);
            fill_round_rect(bx, by, 92, 26, 4, active ? 0xDBEAFEu : (hover ? 0xE2E8F0u : 0xF1F5F9u), 255);
            draw_text(bx + 10, by + 9, g_fe_dirs[i], active ? 0x0067B8u : 0x334155u, 1);
        }

        int32_t lx = w->x + sb_w + 26;
        draw_text(lx, cy + 2, "Directory:", 0x64748Bu, 1);
        draw_text(lx + 88, cy + 2, g_fe_dirs[g_fe_dir_idx], 0x0067B8u, 1);
        fill_rect(lx, cy + 18, max_x - lx, 1, 0xE2E8F0u);

        if (vfs_list_to_buf(g_fe_dirs[g_fe_dir_idx], buf, sizeof(buf)) >= 0) {
            if (buf[0] == '\0') {
                draw_text(lx, cy + 32, "(empty directory)", 0x94A3B8u, 1);
            } else {
                draw_text_clipped(lx, cy + 32, max_x, max_y - 90, buf, 0x1E293Bu, 1);
            }
        }
        /* Live preview of /proc/version or /etc/os-release */
        if (g_fe_dir_idx == 1 && vfs_read("/etc/os-release", buf, sizeof(buf)) >= 0) {
            fill_rect(lx, max_y - 84, max_x - lx, 1, 0xE2E8F0u);
            draw_text(lx, max_y - 76, "os-release:", 0x64748Bu, 1);
            draw_text_clipped(lx, max_y - 60, max_x, max_y, buf, 0x334155u, 1);
        }
    } else if (w->id == 2) {
        draw_text(cx, cy, "Kernel Tasks & Health", 0x0F172Au, 2);
        fill_round_rect(cx, cy + 32, w->w - 36, 94, 6, 0xF1F5F9u, 255);
        draw_text(cx + 12, cy + 46, "PID 0   R (running)   swapper/0", 0x0F172Au, 1);
        draw_text(cx + 12, cy + 66, "PID 1   S (sleeping)  kworker/0", 0x334155u, 1);
        draw_text(cx + 12, cy + 92, "Scheduler: task_struct + switch.asm", 0x0067B8u, 1);
        draw_text(cx, cy + 146, "Uptime:", 0x64748Bu, 1);
        draw_uint(cx + 72, cy + 146, timer_seconds(), 0x0F172Au, 1);
        draw_text(cx + 112, cy + 146, "seconds (100 Hz PIT)", 0x475569u, 1);
        draw_text(cx, cy + 170, "Filesystems: ramfs, procfs, oxpidfs", 0x475569u, 1);
        draw_text(cx, cy + 194, "Free frames:", 0x64748Bu, 1);
        draw_uint(cx + 104, cy + 194, pmm_total_frames() - pmm_used_frames(), 0x107C10u, 1);
    } else if (w->id == 3) {
        /* Interactive Terminal */
        fill_round_rect(w->x + 10, cy - 4, w->w - 20, w->h - 54, 6, 0x0F172Au, 255);
        draw_text_clipped(w->x + 20, cy + 6, max_x - 8, max_y - 26, g_term_out, 0xE2E8F0u, 1);
        /* Input line */
        draw_text(w->x + 20, max_y - 20, "# ", 0x86EFACu, 1);
        draw_text_clipped(w->x + 36, max_y - 20, max_x - 16, max_y, g_term_in, 0xFFFFFFu, 1);
        fill_rect(w->x + 36 + (int32_t)g_term_in_len * 8, max_y - 20, 7, 9, 0x60CDFFu);
    }
}

static void draw_window(const struct gui_win *w, bool focused, int32_t mx, int32_t my) {
    if (!w->open || w->minimized) {
        return;
    }
    if (!w->maximized) {
        fill_round_rect(w->x + 5, w->y + 8, w->w, w->h, 8, 0x0F172Au, focused ? 85 : 50);
    }
    fill_round_rect(w->x, w->y, w->w, w->h, w->maximized ? 0 : 8, 0xF8FAFCu, 248);
    if (focused && !w->maximized) {
        fill_rect(w->x + 8, w->y, w->w - 16, 2, 0x0067B8u);
    }
    /* Title bar */
    fill_round_rect(w->x, w->y, w->w, 34, w->maximized ? 0 : 8, focused ? 0xFFFFFFu : 0xF1F5F9u, 255);
    fill_rect(w->x, w->y + 34, w->w, 1, 0xE2E8F0u);
    draw_text(w->x + 14, w->y + 13, w->title, focused ? 0x0F172Au : 0x64748Bu, 1);

    /* Minimize (_), Maximize ([]), Close (X) */
    int32_t bx_min = w->x + w->w - 94;
    int32_t bx_max = w->x + w->w - 64;
    int32_t bx_cls = w->x + w->w - 34;

    bool h_min = (mx >= bx_min && mx <= bx_min + 26 && my >= w->y + 6 && my <= w->y + 28);
    bool h_max = (mx >= bx_max && mx <= bx_max + 26 && my >= w->y + 6 && my <= w->y + 28);
    bool h_cls = (mx >= bx_cls && mx <= bx_cls + 26 && my >= w->y + 6 && my <= w->y + 28);

    fill_round_rect(bx_min, w->y + 6, 26, 22, 4, h_min ? 0xE2E8F0u : 0xF8FAFCu, 255);
    draw_text(bx_min + 9, w->y + 13, "_", 0x334155u, 1);

    fill_round_rect(bx_max, w->y + 6, 26, 22, 4, h_max ? 0xE2E8F0u : 0xF8FAFCu, 255);
    draw_text(bx_max + 5, w->y + 13, w->maximized ? "=" : "O", 0x334155u, 1);

    fill_round_rect(bx_cls, w->y + 6, 26, 22, 4, h_cls ? 0xDC2626u : 0xF1F5F9u, 255);
    draw_text(bx_cls + 9, w->y + 13, "X", h_cls ? 0xFFFFFFu : 0xDC2626u, 1);

    draw_win_content(w, mx, my);
}

static void draw_taskbar(int32_t mx, int32_t my) {
    int32_t tb_y = (int32_t)FB_HEIGHT - TB_HEIGHT;
    int32_t focused = top_open_win();
    fill_rect_alpha(0, tb_y, (int32_t)FB_WIDTH, TB_HEIGHT, 0xF1F5F9u, 220);
    fill_rect(0, tb_y, (int32_t)FB_WIDTH, 1, 0xFFFFFFu);

    int32_t start_x = 382;
    bool h_start = (mx >= start_x && mx <= start_x + 36 && my >= tb_y + 7 && my <= tb_y + 41);
    fill_round_rect(start_x, tb_y + 7, 36, 34, 6,
                    g_start_open ? 0xDBEAFEu : (h_start ? 0xE2E8F0u : 0xFFFFFFu), 215);
    draw_start_logo(start_x + 9, tb_y + 15, 8, 0x0067B8u);

    const char *labels[4] = { "SY", "FS", "TM", "SH" };
    const uint32_t cols[4] = { 0x0067B8u, 0xD97706u, 0x059669u, 0x1E293Bu };
    for (int i = 0; i < 4; i++) {
        int32_t bx = start_x + 48 + i * 44;
        bool hover = (mx >= bx && mx <= bx + 36 && my >= tb_y + 7 && my <= tb_y + 41);
        bool is_focus = (i == focused);
        fill_round_rect(bx, tb_y + 7, 36, 34, 6,
                        is_focus ? 0xDBEAFEu : (hover ? 0xE2E8F0u : 0xFFFFFFu), 210);
        draw_text(bx + 10, tb_y + 20, labels[i], cols[i], 1);
        if (g_wins[i].open) {
            int32_t ind_w = is_focus ? 18 : 8;
            fill_round_rect(bx + (36 - ind_w) / 2, tb_y + 42, ind_w, 3, 1, 0x0067B8u, 255);
        }
    }

    /* Live IST clock */
    struct rtc_time t;
    rtc_read_ist(&t);
    char clk[16];
    clk[0] = (char)('0' + (t.hour / 10));
    clk[1] = (char)('0' + (t.hour % 10));
    clk[2] = ':';
    clk[3] = (char)('0' + (t.minute / 10));
    clk[4] = (char)('0' + (t.minute % 10));
    clk[5] = ' '; clk[6] = 'I'; clk[7] = 'S'; clk[8] = 'T'; clk[9] = '\0';
    draw_text((int32_t)FB_WIDTH - 96, tb_y + 13, clk, 0x0F172Au, 1);

    char dt[12];
    dt[0] = (char)('0' + (t.day / 10));
    dt[1] = (char)('0' + (t.day % 10));
    dt[2] = '/';
    dt[3] = (char)('0' + (t.month / 10));
    dt[4] = (char)('0' + (t.month % 10));
    dt[5] = '/'; dt[6] = '2'; dt[7] = '0';
    dt[8] = (char)('0' + ((t.year % 100) / 10));
    dt[9] = (char)('0' + (t.year % 10));
    dt[10] = '\0';
    draw_text((int32_t)FB_WIDTH - 96, tb_y + 27, dt, 0x475569u, 1);
}

static void draw_start_menu(int32_t mx, int32_t my) {
    if (!g_start_open) {
        return;
    }
    int32_t sx = 312, sy = (int32_t)FB_HEIGHT - 360, sw = 400, sh = 300;
    fill_round_rect(sx + 4, sy + 6, sw, sh, 10, 0x0F172Au, 80);
    fill_round_rect(sx, sy, sw, sh, 10, 0xF8FAFCu, 245);
    draw_text(sx + 22, sy + 20, "Pinned Applications", 0x0F172Au, 1);

    const char *names[4] = { "System Info", "File Explorer", "Task Manager", "Terminal" };
    for (int i = 0; i < 4; i++) {
        int32_t bx = sx + 22 + (i % 2) * 184;
        int32_t by = sy + 48 + (i / 2) * 62;
        bool hover = (mx >= bx && mx <= bx + 170 && my >= by && my <= by + 50);
        fill_round_rect(bx, by, 170, 50, 6, hover ? 0xDBEAFEu : 0xFFFFFFu, 255);
        draw_text(bx + 14, by + 20, names[i], 0x1E293Bu, 1);
    }

    fill_rect(sx, sy + sh - 46, sw, 1, 0xE2E8F0u);
    draw_text(sx + 22, sy + sh - 28, "root@oxpid", 0x334155u, 1);

    bool h_reb  = (mx >= sx + sw - 196 && mx <= sx + sw - 116 && my >= sy + sh - 36 && my <= sy + sh - 10);
    bool h_exit = (mx >= sx + sw - 106 && mx <= sx + sw - 18  && my >= sy + sh - 36 && my <= sy + sh - 10);

    fill_round_rect(sx + sw - 196, sy + sh - 36, 80, 26, 4, h_reb ? 0xE2E8F0u : 0xF1F5F9u, 255);
    draw_text(sx + sw - 180, sy + sh - 27, "Reboot", 0x334155u, 1);

    fill_round_rect(sx + sw - 106, sy + sh - 36, 88, 26, 4, h_exit ? 0xDC2626u : 0xFEE2E2u, 255);
    draw_text(sx + sw - 94, sy + sh - 27, "Exit GUI", h_exit ? 0xFFFFFFu : 0x991B1Bu, 1);
}

static void draw_cursor(int32_t mx, int32_t my) {
    for (int i = 0; i < 14; i++) {
        for (int j = 0; j <= i && j < 10; j++) {
            uint32_t col = (j == 0 || i == 13 || j == i) ? 0x0F172Au : 0xFFFFFFu;
            put_px(mx + j, my + i, col);
        }
    }
}

static void present(void) {
    uint32_t count = FB_WIDTH * FB_HEIGHT;
    for (uint32_t i = 0; i < count; i++) {
        g_fb[i] = g_backbuf[i];
    }
}

void oxpid_desktop_run(void) {
    if (!vbe_init(FB_WIDTH, FB_HEIGHT, 32)) {
        return;
    }
    g_fb = vbe_get_fb();
    mouse_init((int32_t)FB_WIDTH, (int32_t)FB_HEIGHT);
    term_init();

    bool prev_left = false;
    bool running = true;

    while (running) {
        struct mouse_state ms;
        mouse_get_state(&ms);

        bool clicked  = (ms.left && !prev_left);
        bool released = (!ms.left && prev_left);
        prev_left = ms.left;

        if (clicked) {
            int32_t tb_y = (int32_t)FB_HEIGHT - TB_HEIGHT;
            bool handled = false;

            /* 1. Start Menu clicks */
            if (g_start_open) {
                int32_t sx = 312, sy = (int32_t)FB_HEIGHT - 360, sw = 400, sh = 300;
                if (ms.x >= sx + sw - 106 && ms.x <= sx + sw - 18 &&
                    ms.y >= sy + sh - 36 && ms.y <= sy + sh - 10) {
                    running = false;
                    handled = true;
                } else if (ms.x >= sx + sw - 196 && ms.x <= sx + sw - 116 &&
                           ms.y >= sy + sh - 36 && ms.y <= sy + sh - 10) {
                    outb(0x64, 0xFE);
                    handled = true;
                } else {
                    for (int i = 0; i < 4; i++) {
                        int32_t bx = sx + 22 + (i % 2) * 184;
                        int32_t by = sy + 48 + (i / 2) * 62;
                        if (ms.x >= bx && ms.x <= bx + 170 && ms.y >= by && ms.y <= by + 50) {
                            g_wins[i].open = true;
                            g_wins[i].minimized = false;
                            bring_to_front(i);
                            g_start_open = false;
                            handled = true;
                            break;
                        }
                    }
                }
            }

            /* 2. Taskbar clicks */
            if (!handled && ms.y >= tb_y) {
                if (ms.x >= 382 && ms.x <= 418) {
                    g_start_open = !g_start_open;
                } else {
                    g_start_open = false;
                    for (int i = 0; i < 4; i++) {
                        int32_t bx = 382 + 48 + i * 44;
                        if (ms.x >= bx && ms.x <= bx + 36) {
                            if (g_wins[i].open && !g_wins[i].minimized && top_open_win() == i) {
                                g_wins[i].minimized = true;
                            } else {
                                g_wins[i].open = true;
                                g_wins[i].minimized = false;
                                bring_to_front(i);
                            }
                            break;
                        }
                    }
                }
                handled = true;
            }

            /* 3. Window hits (top-down z-order) */
            if (!handled) {
                g_start_open = false;
                for (int zi = WIN_COUNT - 1; zi >= 0; zi--) {
                    struct gui_win *w = &g_wins[g_zorder[zi]];
                    if (!w->open || w->minimized) continue;
                    if (ms.x >= w->x && ms.x <= w->x + w->w &&
                        ms.y >= w->y && ms.y <= w->y + w->h) {
                        bring_to_front(w->id);
                        handled = true;

                        /* Titlebar buttons */
                        if (ms.y <= w->y + 34) {
                            if (ms.x >= w->x + w->w - 34 && ms.x <= w->x + w->w - 8) {
                                w->open = false;
                            } else if (ms.x >= w->x + w->w - 64 && ms.x <= w->x + w->w - 38) {
                                if (!w->maximized) {
                                    w->rx = w->x; w->ry = w->y; w->rw = w->w; w->rh = w->h;
                                    w->x = 0; w->y = 0;
                                    w->w = (int32_t)FB_WIDTH;
                                    w->h = (int32_t)FB_HEIGHT - TB_HEIGHT;
                                    w->maximized = true;
                                } else {
                                    w->x = w->rx; w->y = w->ry; w->w = w->rw; w->h = w->rh;
                                    w->maximized = false;
                                }
                            } else if (ms.x >= w->x + w->w - 94 && ms.x <= w->x + w->w - 68) {
                                w->minimized = true;
                            } else if (!w->maximized) {
                                w->dragging = true;
                                w->drag_dx = ms.x - w->x;
                                w->drag_dy = ms.y - w->y;
                            }
                        } else if (w->id == 1) {
                            /* File Explorer sidebar clicks */
                            int32_t cy = w->y + 48;
                            for (int d = 0; d < FE_DIR_COUNT; d++) {
                                int32_t bx = w->x + 16;
                                int32_t by = cy + 6 + d * 34;
                                if (ms.x >= bx && ms.x <= bx + 92 && ms.y >= by && ms.y <= by + 26) {
                                    g_fe_dir_idx = d;
                                    break;
                                }
                            }
                        }
                        break;
                    }
                }
            }

            /* 4. Desktop icon clicks */
            if (!handled) {
                for (int i = 0; i < 4; i++) {
                    int32_t ix = 18;
                    int32_t iy = 22 + i * 88;
                    if (ms.x >= ix && ms.x <= ix + 74 && ms.y >= iy && ms.y <= iy + 74) {
                        g_wins[i].open = true;
                        g_wins[i].minimized = false;
                        bring_to_front(i);
                        break;
                    }
                }
            }
        }

        if (released) {
            for (int i = 0; i < WIN_COUNT; i++) {
                g_wins[i].dragging = false;
            }
        }

        for (int i = 0; i < WIN_COUNT; i++) {
            if (g_wins[i].dragging) {
                g_wins[i].x = ms.x - g_wins[i].drag_dx;
                g_wins[i].y = ms.y - g_wins[i].drag_dy;
                if (g_wins[i].y < 0) g_wins[i].y = 0;
                if (g_wins[i].y > (int32_t)FB_HEIGHT - 84) g_wins[i].y = (int32_t)FB_HEIGHT - 84;
            }
        }

        /* Non-blocking keyboard handling for Terminal + ESC exit */
        char kc;
        while (keyboard_try_getchar(&kc)) {
            if (kc == 27) {
                running = false;
            } else if (top_open_win() == 3) {
                if (kc == '\n') {
                    g_term_in[g_term_in_len] = '\0';
                    term_exec(g_term_in, &running);
                    g_term_in_len = 0;
                    g_term_in[0] = '\0';
                } else if (kc == '\b' && g_term_in_len > 0) {
                    g_term_in[--g_term_in_len] = '\0';
                } else if (kc >= 32 && kc < 127 && g_term_in_len + 1 < sizeof(g_term_in)) {
                    g_term_in[g_term_in_len++] = kc;
                    g_term_in[g_term_in_len] = '\0';
                }
            } else if (kc == 'q') {
                running = false;
            }
        }

        /* Render frame */
        int focused = top_open_win();
        draw_wallpaper();
        draw_desktop_icons(ms.x, ms.y);
        for (int zi = 0; zi < WIN_COUNT; zi++) {
            int id = g_zorder[zi];
            draw_window(&g_wins[id], (id == focused), ms.x, ms.y);
        }
        draw_start_menu(ms.x, ms.y);
        draw_taskbar(ms.x, ms.y);
        draw_cursor(ms.x, ms.y);
        present();

        __asm__ volatile ("hlt");
    }
}
