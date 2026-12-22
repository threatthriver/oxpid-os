#include "../gui_internal.h"
#include <oxpid/diskfs.h>
#include <oxpid/io.h>

static char g_set_msg[48] = "OXPID Desktop 2.0 Settings";

void app_settings_draw(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 18;
    int32_t cy = w->y + TITLE_H + 14;
    int32_t cw = w->w - 36;

    /* Theme Section */
    draw_text(cx, cy, "APPEARANCE THEME", g_theme->text_muted, 1);
    int32_t ty = cy + 18;
    int32_t tw = (cw - 12) / 2;
    for (int i = 0; i < THEME_COUNT; i++) {
        const struct ui_theme *th = gui_theme_get(i);
        int32_t bx = cx + (i % 2) * (tw + 12);
        int32_t by = ty + (i / 2) * 48;
        bool active = (g_theme_id == i);
        bool hov = (mx >= bx && mx <= bx + tw && my >= by && my <= by + 40);
        fill_round_rect(bx, by, tw, 40, 8, active ? g_theme->accent_soft : (hov ? g_theme->card_hover : g_theme->card_bg), 255);
        draw_round_rect_border(bx, by, tw, 40, 8, active ? g_theme->accent : g_theme->border, active ? 220 : 160);
        fill_circle_aa(bx + 20, by + 20, 9, th->win_bg, 255);
        draw_circle_outline(bx + 20, by + 20, 9, th->accent, 255);
        fill_circle_aa(bx + 20, by + 20, 4, th->accent, 255);
        draw_text(bx + 38, by + 16, th->name, g_theme->text, 1);
    }

    /* Wallpaper Section */
    int32_t wy = ty + 110;
    draw_text(cx, wy, "DESKTOP WALLPAPER", g_theme->text_muted, 1);
    int32_t wy2 = wy + 18;
    int32_t ww = (cw - 18) / 4;
    static const uint32_t sw_c0[4] = { 0x0EA5E9u, 0x10B981u, 0x93C5FDu, 0xF97316u };
    static const uint32_t sw_c1[4] = { 0x6366F1u, 0x06B6D4u, 0xA78BFAu, 0xEC4899u };

    for (int i = 0; i < WALL_COUNT; i++) {
        int32_t bx = cx + i * (ww + 6);
        bool active = (g_wall_id == i);
        bool hov = (mx >= bx && mx <= bx + ww && my >= wy2 && my <= wy2 + 62);
        fill_round_rect(bx, wy2, ww, 62, 8, active ? g_theme->accent_soft : g_theme->card_bg, 255);
        fill_rect_vgrad(bx + 6, wy2 + 6, ww - 12, 32, sw_c0[i], sw_c1[i]);
        draw_round_rect_border(bx, wy2, ww, 62, 8, active ? g_theme->accent : (hov ? g_theme->highlight : g_theme->border), 220);
        draw_text_centered(bx + ww / 2, wy2 + 45, gui_wallpaper_name(i), g_theme->text, 1);
    }

    /* System Actions */
    int32_t ay = wy2 + 80;
    draw_text(cx, ay, "SYSTEM ACTIONS", g_theme->text_muted, 1);
    int32_t ay2 = ay + 18;
    int32_t aw = (cw - 18) / 4;
    const char *acts[4] = { "Sync Disk", "Reboot", "Power Off", "Exit GUI" };
    uint32_t cols[4] = { g_theme->ok, g_theme->accent, g_theme->warn, g_theme->danger };

    for (int i = 0; i < 4; i++) {
        int32_t bx = cx + i * (aw + 6);
        bool hov = (mx >= bx && mx <= bx + aw && my >= ay2 && my <= ay2 + 32);
        fill_round_rect(bx, ay2, aw, 32, 7, hov ? g_theme->card_hover : g_theme->card_bg, 255);
        draw_round_rect_border(bx, ay2, aw, 32, 7, hov ? cols[i] : g_theme->border, 200);
        draw_text_centered(bx + aw / 2, ay2 + 12, acts[i], cols[i], 1);
    }

    draw_text(cx, ay2 + 46, g_set_msg, g_theme->text_dim, 1);
}

void app_settings_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 18;
    int32_t cy = w->y + TITLE_H + 14;
    int32_t cw = w->w - 36;

    int32_t ty = cy + 18;
    int32_t tw = (cw - 12) / 2;
    for (int i = 0; i < THEME_COUNT; i++) {
        int32_t bx = cx + (i % 2) * (tw + 12);
        int32_t by = ty + (i / 2) * 48;
        if (mx >= bx && mx <= bx + tw && my >= by && my <= by + 40) {
            gui_set_theme(i);
            return;
        }
    }

    int32_t wy2 = ty + 128;
    int32_t ww = (cw - 18) / 4;
    for (int i = 0; i < WALL_COUNT; i++) {
        int32_t bx = cx + i * (ww + 6);
        if (mx >= bx && mx <= bx + ww && my >= wy2 && my <= wy2 + 62) {
            gui_set_wallpaper(i);
            return;
        }
    }

    int32_t ay2 = wy2 + 98;
    int32_t aw = (cw - 18) / 4;
    for (int i = 0; i < 4; i++) {
        int32_t bx = cx + i * (aw + 6);
        if (mx >= bx && mx <= bx + aw && my >= ay2 && my <= ay2 + 32) {
            if (i == 0) {
                if (diskfs_sync_all()) {
                    g_set_msg[0] = 'V'; g_set_msg[1] = 'F'; g_set_msg[2] = 'S';
                    g_set_msg[3] = ' '; g_set_msg[4] = 's'; g_set_msg[5] = 'y';
                    g_set_msg[6] = 'n'; g_set_msg[7] = 'c'; g_set_msg[8] = 'e';
                    g_set_msg[9] = 'd'; g_set_msg[10] = '!'; g_set_msg[11] = '\0';
                }
            } else if (i == 1) {
                outb(0x64, 0xFE);
            } else if (i == 2) {
                outw(0x604, 0x2000);
                g_desktop_running = false;
            } else if (i == 3) {
                g_desktop_running = false;
            }
            return;
        }
    }
}
