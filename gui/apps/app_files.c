#include "../gui_internal.h"
#include <oxpid/vfs.h>
#include <oxpid/string.h>

#define FE_DIR_COUNT 8
static const char *g_fe_dirs[FE_DIR_COUNT] = {
    "/", "/etc", "/proc", "/data", "/tmp", "/home", "/var", "/bin"
};

static int  g_fe_dir_idx = 1;
static char g_fe_selected_path[96] = "/etc/os-release";
static char g_fe_selected_name[36] = "os-release";
static char g_fe_raw_buf[512];
static char g_fe_preview_buf[512];
static char g_fe_entries[24][36];
static bool g_fe_entry_is_dir[24];
static int  g_fe_entry_count = 0;
static uint32_t g_note_seq = 1;

static void fe_build_child(const char *dir, const char *name, char *out, size_t max_len) {
    size_t pos = 0;
    if (strcmp(dir, "/") == 0) {
        if (pos + 1u < max_len) out[pos++] = '/';
    } else {
        while (*dir && pos + 1u < max_len) out[pos++] = *dir++;
        if (pos + 1u < max_len) out[pos++] = '/';
    }
    while (*name && pos + 1u < max_len) out[pos++] = *name++;
    out[pos] = '\0';
}

static void fe_load_selected(void) {
    g_fe_preview_buf[0] = '\0';
    if (g_fe_selected_path[0] == '\0') return;
    int n = vfs_read(g_fe_selected_path, g_fe_preview_buf, sizeof(g_fe_preview_buf) - 1u);
    if (n >= 0) g_fe_preview_buf[n] = '\0';
}

void app_files_refresh(void) {
    g_fe_entry_count = 0;
    const char *dir = g_fe_dirs[g_fe_dir_idx];
    if (vfs_list_to_buf(dir, g_fe_raw_buf, sizeof(g_fe_raw_buf)) < 0) return;

    const char *p = g_fe_raw_buf;
    while (*p && g_fe_entry_count < 24) {
        size_t len = 0;
        char *dst = g_fe_entries[g_fe_entry_count];
        while (*p && *p != '\n' && len + 1u < 36u) dst[len++] = *p++;
        while (*p && *p != '\n') p++;
        if (*p == '\n') p++;
        if (len == 0) continue;

        bool is_dir = (dst[len - 1u] == '/');
        dst[is_dir ? len - 1u : len] = '\0';
        g_fe_entry_is_dir[g_fe_entry_count] = is_dir;
        g_fe_entry_count++;
    }

    if (g_fe_selected_path[0] == '\0') {
        for (int i = 0; i < g_fe_entry_count; i++) {
            if (!g_fe_entry_is_dir[i]) {
                fe_build_child(dir, g_fe_entries[i], g_fe_selected_path, sizeof(g_fe_selected_path));
                str_cpy(g_fe_selected_name, g_fe_entries[i]);
                break;
            }
        }
    }
    fe_load_selected();
}

void app_files_init(void) {
    g_fe_dir_idx = 1;
    str_cpy(g_fe_selected_path, "/etc/os-release");
    str_cpy(g_fe_selected_name, "os-release");
    app_files_refresh();
}

static void fe_select_dir(int idx) {
    if (idx < 0 || idx >= FE_DIR_COUNT) return;
    g_fe_dir_idx = idx;
    g_fe_selected_path[0] = '\0';
    g_fe_selected_name[0] = '\0';
    app_files_refresh();
}

void app_files_draw(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t pad = 12;
    int32_t top = w->y + TITLE_H + 8;
    int32_t bot = w->y + w->h - 12;
    int32_t sb_w = 104;

    fill_round_rect(w->x + pad, top, sb_w, bot - top, 8, g_theme->sidebar_bg, 255);
    draw_round_rect_border(w->x + pad, top, sb_w, bot - top, 8, g_theme->border, 160);
    draw_text(w->x + pad + 10, top + 10, "LOCATIONS", g_theme->text_dim, 1);

    for (int i = 0; i < FE_DIR_COUNT; i++) {
        int32_t bx = w->x + pad + 6;
        int32_t by = top + 28 + i * 30;
        if (by + 26 > bot - 6) break;
        bool active = (i == g_fe_dir_idx);
        bool hov = (mx >= bx && mx <= bx + sb_w - 12 && my >= by && my <= by + 24);
        if (active || hov) {
            fill_round_rect(bx, by, sb_w - 12, 24, 6,
                            active ? g_theme->accent_soft : g_theme->card_hover, 255);
        }
        if (active) fill_round_rect(bx, by + 4, 3, 16, 1, g_theme->accent, 255);
        draw_text(bx + 12, by + 8, g_fe_dirs[i], active ? g_theme->accent : g_theme->text_muted, 1);
    }

    int32_t lx = w->x + pad + sb_w + 12;
    int32_t lw = w->x + w->w - pad - lx;

    /* Toolbar */
    fill_round_rect(lx, top, lw, 30, 7, g_theme->card_bg, 255);
    draw_round_rect_border(lx, top, lw, 30, 7, g_theme->border, 180);
    draw_text(lx + 10, top + 11, g_fe_dirs[g_fe_dir_idx], g_theme->accent, 1);

    int32_t bx_rel = lx + lw - 62;
    int32_t bx_new = bx_rel - 48;
    int32_t bx_del = bx_new - 44;

    bool h_del = (mx >= bx_del && mx <= bx_del + 38 && my >= top + 4 && my <= top + 26);
    bool h_new = (mx >= bx_new && mx <= bx_new + 42 && my >= top + 4 && my <= top + 26);
    bool h_rel = (mx >= bx_rel && mx <= bx_rel + 56 && my >= top + 4 && my <= top + 26);

    fill_round_rect(bx_del, top + 4, 38, 22, 5, h_del ? g_theme->danger : g_theme->sidebar_bg, 255);
    draw_text_centered(bx_del + 19, top + 11, "Del", h_del ? 0xFFFFFFu : g_theme->danger, 1);

    fill_round_rect(bx_new, top + 4, 42, 22, 5, h_new ? g_theme->accent_soft : g_theme->sidebar_bg, 255);
    draw_text_centered(bx_new + 21, top + 11, "New", h_new ? g_theme->accent : g_theme->ok, 1);

    fill_round_rect(bx_rel, top + 4, 56, 22, 5, h_rel ? g_theme->accent_soft : g_theme->sidebar_bg, 255);
    draw_text_centered(bx_rel + 28, top + 11, "Reload", h_rel ? g_theme->accent : g_theme->text_muted, 1);

    /* Entries */
    int32_t list_y = top + 38;
    int32_t prev_h = 120;
    int32_t list_h = bot - list_y - prev_h - 10;
    if (list_h < 60) list_h = 60;

    fill_round_rect(lx, list_y, lw, list_h, 8, g_theme->card_bg, 255);
    draw_round_rect_border(lx, list_y, lw, list_h, 8, g_theme->border, 180);

    if (g_fe_entry_count == 0) {
        draw_text_centered(lx + lw / 2, list_y + list_h / 2 - 4, "(empty directory)", g_theme->text_dim, 1);
    } else {
        int32_t row_h = 24;
        int max_rows = (list_h - 8) / row_h;
        for (int i = 0; i < g_fe_entry_count && i < max_rows; i++) {
            int32_t ry = list_y + 4 + i * row_h;
            bool is_sel = (!g_fe_entry_is_dir[i] && strcmp(g_fe_entries[i], g_fe_selected_name) == 0);
            bool hov = (mx >= lx + 4 && mx <= lx + lw - 4 && my >= ry && my <= ry + row_h - 2);
            if (is_sel || hov) {
                fill_round_rect(lx + 4, ry, lw - 8, row_h - 2, 5,
                                is_sel ? g_theme->accent_soft : g_theme->card_hover, 255);
            }
            if (g_fe_entry_is_dir[i]) {
                fill_round_rect(lx + 12, ry + 5, 12, 10, 2, 0xF59E0Bu, 255);
                fill_rect(lx + 12, ry + 3, 6, 3, 0xFBBF24u);
                draw_text_trunc(lx + 32, ry + 7, (lw - 84) / 8, g_fe_entries[i], g_theme->text);
                draw_text(lx + lw - 44, ry + 7, "DIR", g_theme->text_dim, 1);
            } else {
                fill_round_rect(lx + 13, ry + 4, 10, 12, 2, g_theme->accent, 215);
                fill_rect(lx + 15, ry + 7, 6, 1, 0xFFFFFFu);
                fill_rect(lx + 15, ry + 10, 6, 1, 0xFFFFFFu);
                draw_text_trunc(lx + 32, ry + 7, (lw - 84) / 8, g_fe_entries[i],
                                is_sel ? g_theme->accent : g_theme->text);
                draw_text(lx + lw - 44, ry + 7, "FILE", g_theme->text_dim, 1);
            }
        }
    }

    /* Preview */
    int32_t py = list_y + list_h + 10;
    fill_round_rect(lx, py, lw, prev_h, 8, g_theme->sidebar_bg, 255);
    draw_round_rect_border(lx, py, lw, prev_h, 8, g_theme->border, 180);
    draw_text(lx + 12, py + 9, "PREVIEW", g_theme->text_dim, 1);
    if (g_fe_selected_path[0]) {
        draw_text_trunc(lx + 80, py + 9, (lw - 92) / 8, g_fe_selected_path, g_theme->accent);
    }
    fill_rect(lx + 1, py + 24, lw - 2, 1, g_theme->border);
    if (g_fe_preview_buf[0]) {
        draw_text_clipped(lx + 12, py + 32, lx + lw - 10, py + prev_h - 6,
                          g_fe_preview_buf, g_theme->text_muted, 1);
    } else {
        draw_text_centered(lx + lw / 2, py + 62, "Click a file to preview", g_theme->text_dim, 1);
    }
}

void app_files_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t pad = 12;
    int32_t top = w->y + TITLE_H + 8;
    int32_t bot = w->y + w->h - 12;
    int32_t sb_w = 104;
    int32_t lx = w->x + pad + sb_w + 12;
    int32_t lw = w->x + w->w - pad - lx;

    int32_t bx_rel = lx + lw - 62;
    int32_t bx_new = bx_rel - 48;
    int32_t bx_del = bx_new - 44;

    if (my >= top + 4 && my <= top + 26) {
        if (mx >= bx_rel && mx <= bx_rel + 56) {
            app_files_refresh();
            return;
        }
        if (mx >= bx_new && mx <= bx_new + 42) {
            char name[32], num[12], full[64];
            uint_to_str(g_note_seq++, num);
            str_cpy(name, "file");
            str_cat(name, num, sizeof(name));
            str_cat(name, ".txt", sizeof(name));
            const char *target_dir = (strcmp(g_fe_dirs[g_fe_dir_idx], "/proc") == 0) ? "/tmp" : g_fe_dirs[g_fe_dir_idx];
            fe_build_child(target_dir, name, full, sizeof(full));
            if (vfs_create(full, "Created from OXPID File Explorer\n")) {
                str_cpy(g_fe_selected_path, full);
                str_cpy(g_fe_selected_name, name);
                app_files_refresh();
            }
            return;
        }
        if (mx >= bx_del && mx <= bx_del + 38 && g_fe_selected_path[0]) {
            if (vfs_remove(g_fe_selected_path)) {
                g_fe_selected_path[0] = '\0';
                g_fe_selected_name[0] = '\0';
                app_files_refresh();
            }
            return;
        }
    }

    for (int d = 0; d < FE_DIR_COUNT; d++) {
        int32_t bx = w->x + pad + 6;
        int32_t by = top + 28 + d * 30;
        if (mx >= bx && mx <= bx + sb_w - 12 && my >= by && my <= by + 24) {
            fe_select_dir(d);
            return;
        }
    }

    int32_t list_y = top + 38;
    int32_t prev_h = 120;
    int32_t list_h = bot - list_y - prev_h - 10;
    if (list_h < 60) list_h = 60;
    if (mx >= lx + 4 && mx <= lx + lw - 4 && my >= list_y + 4 && my < list_y + list_h - 4) {
        int idx = (my - (list_y + 4)) / 24;
        if (idx >= 0 && idx < g_fe_entry_count) {
            if (g_fe_entry_is_dir[idx]) {
                char target[64];
                fe_build_child(g_fe_dirs[g_fe_dir_idx], g_fe_entries[idx], target, sizeof(target));
                for (int d = 0; d < FE_DIR_COUNT; d++) {
                    if (strcmp(g_fe_dirs[d], target) == 0) {
                        fe_select_dir(d);
                        return;
                    }
                }
            } else {
                fe_build_child(g_fe_dirs[g_fe_dir_idx], g_fe_entries[idx],
                               g_fe_selected_path, sizeof(g_fe_selected_path));
                str_cpy(g_fe_selected_name, g_fe_entries[idx]);
                fe_load_selected();
            }
        }
    }
}
