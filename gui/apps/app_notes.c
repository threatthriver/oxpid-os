#include "../gui_internal.h"
#include <oxpid/vfs.h>
#include <oxpid/diskfs.h>
#include <oxpid/timer.h>
#include <oxpid/string.h>

#define NOTES_PATH "/tmp/notes.txt"
#define NOTES_MAX  250

static char   g_notes_buf[NOTES_MAX];
static size_t g_notes_len = 0;
static char   g_notes_status[48] = "Ready";

static void notes_load(void) {
    int n = vfs_read(NOTES_PATH, g_notes_buf, NOTES_MAX - 1u);
    if (n >= 0) {
        g_notes_buf[n] = '\0';
        g_notes_len = (size_t)n;
        str_cpy(g_notes_status, "Loaded /tmp/notes.txt");
    } else {
        str_cpy(g_notes_buf, "Welcome to OXPID Notes!\nType directly here and click Save.\n");
        g_notes_len = strlen(g_notes_buf);
        str_cpy(g_notes_status, "New draft (/tmp/notes.txt)");
    }
}

void app_notes_init(void) {
    notes_load();
}

void app_notes_draw(const struct gui_win *w, bool focused, int32_t mx, int32_t my) {
    int32_t tx = w->x + 12;
    int32_t ty = w->y + TITLE_H + 8;
    int32_t tw = w->w - 24;
    int32_t th = w->h - TITLE_H - 20;

    /* Toolbar buttons */
    const char *btns[4] = { "Load", "Save", "Sync Disk", "Clear" };
    int32_t bx = tx;
    for (int i = 0; i < 4; i++) {
        int32_t bw = text_width(btns[i], 1) + 20;
        bool hov = (mx >= bx && mx <= bx + bw && my >= ty && my <= ty + 24);
        uint32_t bg = (i == 1) ? g_theme->accent_soft : (hov ? g_theme->card_hover : g_theme->card_bg);
        uint32_t fg = (i == 1) ? g_theme->accent : (i == 3 ? g_theme->danger : g_theme->text);
        fill_round_rect(bx, ty, bw, 24, 6, bg, 255);
        draw_round_rect_border(bx, ty, bw, 24, 6, hov ? g_theme->accent : g_theme->border, 190);
        draw_text_centered(bx + bw / 2, ty + 8, btns[i], fg, 1);
        bx += bw + 8;
    }

    /* Editor area */
    int32_t ey = ty + 32;
    int32_t eh = th - 58;
    fill_round_rect(tx, ey, tw, eh, 8, g_theme->sidebar_bg, 255);
    draw_round_rect_border(tx, ey, tw, eh, 8, focused ? g_theme->accent : g_theme->border, focused ? 170 : 190);

    int32_t cols = (tw - 24) / 8;
    if (cols < 8) cols = 8;
    int32_t cx = tx + 12;
    int32_t cy = ey + 10;
    int32_t col = 0;
    for (size_t i = 0; i < g_notes_len; i++) {
        char ch = g_notes_buf[i];
        if (ch == '\n' || col >= cols) {
            cx = tx + 12;
            cy += 12;
            col = 0;
            if (cy + 10 > ey + eh - 6) break;
            if (ch == '\n') continue;
        }
        draw_char(cx, cy, ch, g_theme->text, 1);
        cx += 8;
        col++;
    }
    if (focused && ((timer_ticks() / 50u) & 1u) == 0u && cy + 10 <= ey + eh - 4) {
        fill_rect(cx, cy, 2, 10, g_theme->accent);
    }

    /* Status bar */
    int32_t sy = ey + eh + 8;
    draw_text(tx + 4, sy + 4, g_notes_status, g_theme->text_muted, 1);
    char cnt[24], num[12];
    uint_to_str((uint32_t)g_notes_len, num);
    str_cpy(cnt, num);
    str_cat(cnt, "/249 B", sizeof(cnt));
    draw_text(tx + tw - text_width(cnt, 1) - 4, sy + 4, cnt, g_theme->text_dim, 1);
}

void app_notes_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t tx = w->x + 12;
    int32_t ty = w->y + TITLE_H + 8;
    const char *btns[4] = { "Load", "Save", "Sync Disk", "Clear" };
    int32_t bx = tx;
    for (int i = 0; i < 4; i++) {
        int32_t bw = text_width(btns[i], 1) + 20;
        if (mx >= bx && mx <= bx + bw && my >= ty && my <= ty + 24) {
            if (i == 0) {
                notes_load();
            } else if (i == 1) {
                if (vfs_write(NOTES_PATH, g_notes_buf)) {
                    str_cpy(g_notes_status, "Saved to /tmp/notes.txt");
                    app_files_refresh();
                } else {
                    str_cpy(g_notes_status, "Save failed");
                }
            } else if (i == 2) {
                vfs_write(NOTES_PATH, g_notes_buf);
                if (diskfs_sync_all()) str_cpy(g_notes_status, "Synced to ATA disk");
                else str_cpy(g_notes_status, "Disk sync failed");
            } else if (i == 3) {
                g_notes_buf[0] = '\0';
                g_notes_len = 0;
                str_cpy(g_notes_status, "Cleared draft");
            }
            return;
        }
        bx += bw + 8;
    }
}

void app_notes_key(char kc) {
    if (kc == '\b') {
        if (g_notes_len > 0) g_notes_buf[--g_notes_len] = '\0';
        return;
    }
    if (kc == '\r') kc = '\n';
    if ((kc == '\n' || (kc >= 32 && kc < 127)) && g_notes_len + 1u < NOTES_MAX) {
        g_notes_buf[g_notes_len++] = kc;
        g_notes_buf[g_notes_len] = '\0';
    }
}
