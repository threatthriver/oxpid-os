#include "gui_internal.h"
#include "font.h"
#include <oxpid/string.h>

void str_cpy(char *dst, const char *src) {
    while (*src) {
        *dst++ = *src++;
    }
    *dst = '\0';
}

void str_cat(char *dst, const char *src, size_t max_len) {
    size_t len = strlen(dst);
    while (*src && len + 1u < max_len) {
        dst[len++] = *src++;
    }
    dst[len] = '\0';
}

void uint_to_str(uint32_t v, char *out) {
    char tmp[16];
    int i = 0, j = 0;
    if (v == 0) {
        out[0] = '0';
        out[1] = '\0';
        return;
    }
    while (v > 0) { tmp[i++] = (char)('0' + (v % 10u)); v /= 10u; }
    while (i > 0) { out[j++] = tmp[--i]; }
    out[j] = '\0';
}

void int_to_str(int32_t v, char *out) {
    if (v < 0) {
        *out++ = '-';
        uint_to_str((uint32_t)(-v), out);
    } else {
        uint_to_str((uint32_t)v, out);
    }
}

void draw_char(int32_t x, int32_t y, char c, uint32_t color, int scale) {
    if (c < 32 || c > 126) return;
    const uint8_t *glyph = FONT8X8[c - 32];
    if (scale == 1) {
        int32_t fw = (int32_t)FB_WIDTH;
        int32_t fh = (int32_t)FB_HEIGHT;
        if (x + 8 <= 0 || y + 8 <= 0 || x >= fw || y >= fh) return;
        for (int row = 0; row < 8; row++) {
            uint8_t bits = glyph[row];
            if (!bits) continue;
            int32_t py = y + row;
            if (py < 0 || py >= fh) continue;
            uint32_t *dst = &g_backbuf[py * fw];
            for (int col = 0; col < 8; col++) {
                if (bits & (1u << col)) {
                    int32_t px = x + col;
                    if (px >= 0 && px < fw) dst[px] = color;
                }
            }
        }
        return;
    }
    for (int row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        if (!bits) continue;
        for (int col = 0; col < 8; col++) {
            if (bits & (1u << col)) {
                fill_rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

void draw_text_clipped(int32_t x, int32_t y, int32_t max_x, int32_t max_y,
                       const char *s, uint32_t color, int scale) {
    int32_t cx = x;
    while (*s) {
        if (*s == '\n') {
            cx = x;
            y += 11 * scale;
            if (y + 8 * scale > max_y) break;
        } else if (*s != '\r') {
            if (cx + 8 * scale <= max_x && y + 8 * scale <= max_y && y >= 0) {
                draw_char(cx, y, *s, color, scale);
            }
            cx += 8 * scale;
        }
        s++;
    }
}

void draw_text(int32_t x, int32_t y, const char *s, uint32_t color, int scale) {
    draw_text_clipped(x, y, (int32_t)FB_WIDTH, (int32_t)FB_HEIGHT, s, color, scale);
}

void draw_text_shadow(int32_t x, int32_t y, const char *s, uint32_t color, uint32_t shadow) {
    draw_text(x + 1, y + 1, s, shadow, 1);
    draw_text(x, y, s, color, 1);
}

int32_t text_width(const char *s, int scale) {
    return (int32_t)strlen(s) * 8 * scale;
}

void draw_text_centered(int32_t cx, int32_t y, const char *s, uint32_t color, int scale) {
    draw_text(cx - text_width(s, scale) / 2, y, s, color, scale);
}

void draw_text_trunc(int32_t x, int32_t y, int32_t max_chars, const char *s, uint32_t color) {
    int32_t cx = x;
    int32_t n = 0;
    while (*s && n < max_chars) {
        if (*s == '\n' || *s == '\r') break;
        draw_char(cx, y, *s, color, 1);
        cx += 8;
        s++;
        n++;
    }
}

void draw_text_tail(int32_t x, int32_t y, int32_t w, int32_t h,
                    const char *text, uint32_t default_color, bool color_logs) {
    int32_t cols = w / 8;
    int32_t max_rows = h / 11;
    if (cols < 8) cols = 8;
    if (max_rows < 1) max_rows = 1;

    #define MAX_VIS_LINES 48
    if (max_rows > MAX_VIS_LINES) max_rows = MAX_VIS_LINES;
    const char *line_starts[MAX_VIS_LINES];
    int line_lens[MAX_VIS_LINES];
    int total_lines = 0;

    const char *p = text;
    while (*p) {
        const char *ls = p;
        int len = 0;
        while (*p && *p != '\n' && len < cols) {
            if (*p == '\r') { p++; continue; }
            p++;
            len++;
        }
        line_starts[total_lines % max_rows] = ls;
        line_lens[total_lines % max_rows] = len;
        total_lines++;
        if (*p == '\n') p++;
    }

    int count = (total_lines < max_rows) ? total_lines : max_rows;
    int start_idx = total_lines - count;

    for (int r = 0; r < count; r++) {
        int slot = (start_idx + r) % max_rows;
        const char *ls = line_starts[slot];
        int len = line_lens[slot];
        uint32_t col = default_color;

        if (color_logs) {
            if (len >= 6 && ls[0] == '[' && ls[2] == 'O' && ls[3] == 'K') {
                col = 0x34D399u;
            } else if (len >= 7 && strncmp(ls, "Booting", 7) == 0) {
                col = 0x38BDF8u;
            } else if (len >= 4 && (strncmp(ls, "ERR", 3) == 0 || strncmp(ls, "FAIL", 4) == 0)) {
                col = 0xF87171u;
            }
        } else {
            if (len >= 11 && strncmp(ls, "root@oxpid:", 11) == 0) {
                col = 0x38BDF8u;
            } else if (len >= 6 && strncmp(ls, "[ OK ]", 6) == 0) {
                col = 0x34D399u;
            } else if (len >= 3 && (strncmp(ls, "sh:", 3) == 0 || strncmp(ls, "cd:", 3) == 0 ||
                                    strncmp(ls, "cat:", 4) == 0 || strncmp(ls, "ls:", 3) == 0)) {
                col = 0xFBBF24u;
            }
        }

        int32_t cx = x;
        int32_t cy = y + r * 11;
        for (int i = 0; i < len; i++) {
            if (ls[i] == '\r') continue;
            draw_char(cx, cy, ls[i], col, 1);
            cx += 8;
        }
    }
}
