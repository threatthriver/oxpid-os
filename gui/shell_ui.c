#include "gui_internal.h"
#include <oxpid/rtc.h>
#include <oxpid/mm.h>
#include <oxpid/timer.h>
#include <oxpid/io.h>
#include <oxpid/string.h>

#define ICON_X     12
#define ICON_W     74
#define ICON_H     66
#define ICON_STEP  71
#define ICON_TOP   34

int32_t dock_w(void) { return 504; }
int32_t dock_x(void) { return ((int32_t)FB_WIDTH - dock_w()) / 2; }
int32_t dock_y(void) { return (int32_t)FB_HEIGHT - DOCK_BOTTOM; }

static void format_ist_time(char *out, bool with_sec) {
    struct rtc_time t;
    rtc_read_ist(&t);
    out[0] = (char)('0' + (t.hour / 10));
    out[1] = (char)('0' + (t.hour % 10));
    out[2] = ':';
    out[3] = (char)('0' + (t.minute / 10));
    out[4] = (char)('0' + (t.minute % 10));
    if (with_sec) {
        out[5] = ':';
        out[6] = (char)('0' + (t.second / 10));
        out[7] = (char)('0' + (t.second % 10));
        out[8] = ' '; out[9] = 'I'; out[10] = 'S'; out[11] = 'T'; out[12] = '\0';
    } else {
        out[5] = ' '; out[6] = 'I'; out[7] = 'S'; out[8] = 'T'; out[9] = '\0';
    }
}

static void format_ist_date(char *out) {
    struct rtc_time t;
    rtc_read_ist(&t);
    out[0] = (char)('0' + (t.day / 10));
    out[1] = (char)('0' + (t.day % 10));
    out[2] = '/';
    out[3] = (char)('0' + (t.month / 10));
    out[4] = (char)('0' + (t.month % 10));
    out[5] = '/'; out[6] = '2'; out[7] = '0';
    out[8] = (char)('0' + ((t.year % 100) / 10));
    out[9] = (char)('0' + (t.year % 10));
    out[10] = '\0';
}

/* Sleek translucent top bar */
void draw_topbar(int32_t mx, int32_t my) {
    fill_rect_alpha(0, 0, (int32_t)FB_WIDTH, TOPBAR_H, g_theme->dock_bg, g_theme->dark ? 185 : 210);
    fill_rect_alpha(0, TOPBAR_H, (int32_t)FB_WIDTH, 1, g_theme->border, 150);

    draw_oxpid_logo(12, 5, 6, g_theme->accent, g_theme->accent_alt);
    draw_text(32, 8, "OXPID OS 1.8", g_theme->text, 1);

    int focused = gui_top_open_win();
    if (focused >= 0) {
        draw_text(140, 8, "|", g_theme->text_dim, 1);
        draw_text(156, 8, g_wins[focused].short_name, g_theme->accent, 1);
    }

    /* Right status items */
    char clk[16];
    format_ist_time(clk, true);
    int32_t cx = (int32_t)FB_WIDTH - text_width(clk, 1) - 14;
    bool h_clk = (mx >= cx - 6 && mx <= (int32_t)FB_WIDTH - 6 && my < TOPBAR_H);
    if (h_clk) fill_round_rect(cx - 6, 3, text_width(clk, 1) + 12, 18, 5, g_theme->card_hover, 180);
    draw_text(cx, 8, clk, g_theme->text, 1);

    char ram_s[16], num[12];
    uint32_t tf = pmm_total_frames();
    uint32_t uf = pmm_used_frames();
    uint32_t pct = (tf > 0) ? (uf * 100u) / tf : 0;
    str_cpy(ram_s, "RAM ");
    uint_to_str(pct, num);
    str_cat(ram_s, num, sizeof(ram_s));
    str_cat(ram_s, "%", sizeof(ram_s));
    int32_t rx = cx - text_width(ram_s, 1) - 20;
    draw_text(rx, 8, ram_s, g_theme->ok, 1);

    int32_t tx = rx - text_width(g_theme->name, 1) - 20;
    draw_text(tx, 8, g_theme->name, g_theme->text_muted, 1);
}

bool handle_topbar_click(int32_t mx, int32_t my) {
    if (my >= TOPBAR_H) return false;
    if (mx < 130) {
        g_start_open = !g_start_open;
    } else if (mx > (int32_t)FB_WIDTH - 120) {
        gui_open_app(APP_CLOCK);
    } else if (mx > (int32_t)FB_WIDTH - 220) {
        gui_open_app(APP_TASKS);
    } else if (mx > (int32_t)FB_WIDTH - 340) {
        gui_open_app(APP_SETTINGS);
    }
    return true;
}

void draw_desktop_icons(int32_t mx, int32_t my) {
    for (int i = 0; i < WIN_COUNT; i++) {
        int32_t ix = ICON_X;
        int32_t iy = ICON_TOP + i * ICON_STEP;
        bool hover = (mx >= ix && mx <= ix + ICON_W && my >= iy && my <= iy + ICON_H);
        bool sel = (g_selected_icon == i);

        if (sel || hover) {
            fill_round_rect(ix, iy, ICON_W, ICON_H, 9,
                            sel ? g_theme->accent : 0xFFFFFFu,
                            sel ? 52 : (g_theme->dark ? 32 : 95));
            draw_round_rect_border(ix, iy, ICON_W, ICON_H, 9,
                                   sel ? g_theme->accent : 0xFFFFFFu,
                                   sel ? 160 : 80);
        }

        draw_soft_shadow(ix + 18, iy + 6, 38, 38, 9, false);
        draw_app_icon(i, ix + 18, iy + 6, 38);

        uint32_t lbl = (g_wall_id == WALL_HORIZON) ? 0x0F172Au : 0xF8FAFCu;
        uint32_t shd = (g_wall_id == WALL_HORIZON) ? 0xE2E8F0u : 0x020617u;
        draw_text_shadow(ix + ICON_W / 2 - text_width(g_wins[i].short_name, 1) / 2, iy + 50,
                         g_wins[i].short_name, lbl, shd);
    }
}

bool handle_desktop_icon_click(int32_t mx, int32_t my) {
    for (int i = 0; i < WIN_COUNT; i++) {
        int32_t ix = ICON_X;
        int32_t iy = ICON_TOP + i * ICON_STEP;
        if (mx >= ix && mx <= ix + ICON_W && my >= iy && my <= iy + ICON_H) {
            g_selected_icon = i;
            gui_open_app(i);
            return true;
        }
    }
    return false;
}

static void draw_win_btn(int32_t x, int32_t y, int kind, bool hover, bool focused) {
    if (hover) {
        uint32_t bg = (kind == 2) ? g_theme->danger : (g_theme->dark ? 0x334155u : 0xE2E8F0u);
        fill_round_rect(x, y, 26, 20, 5, bg, 255);
    }
    uint32_t fg = hover
        ? ((kind == 2) ? 0xFFFFFFu : g_theme->text)
        : (focused ? g_theme->text_muted : g_theme->text_dim);

    int32_t cx = x + 13;
    int32_t cy = y + 10;
    if (kind == 0) {
        fill_rect(cx - 5, cy + 2, 10, 2, fg);
    } else if (kind == 1) {
        fill_rect(cx - 5, cy - 4, 10, 1, fg);
        fill_rect(cx - 5, cy + 4, 10, 1, fg);
        fill_rect(cx - 5, cy - 4, 1, 9, fg);
        fill_rect(cx + 4, cy - 4, 1, 9, fg);
    } else {
        draw_line(cx - 4, cy - 4, cx + 4, cy + 4, fg);
        draw_line(cx - 3, cy - 4, cx + 4, cy + 3, fg);
        draw_line(cx + 4, cy - 4, cx - 4, cy + 4, fg);
        draw_line(cx + 3, cy - 4, cx - 4, cy + 3, fg);
    }
}

void draw_window(const struct gui_win *w, bool focused, int32_t mx, int32_t my) {
    if (!w->open || w->minimized) return;

    int32_t r = w->maximized ? 0 : 12;
    if (!w->maximized) draw_soft_shadow(w->x, w->y, w->w, w->h, r, focused);

    fill_round_rect(w->x, w->y, w->w, w->h, r, g_theme->win_bg, g_theme->win_alpha);
    fill_round_rect_top(w->x, w->y, w->w, TITLE_H, r,
                        focused ? g_theme->title_active : g_theme->title_inactive, 255);
    fill_rect(w->x, w->y + TITLE_H, w->w, 1, g_theme->border);
    if (!w->maximized) {
        fill_rect_alpha(w->x + r, w->y + 1, w->w - 2 * r, 1, g_theme->highlight, g_theme->dark ? 95 : 190);
    }

    draw_app_icon(w->id, w->x + 11, w->y + 8, 18);
    draw_text(w->x + 36, w->y + 13, w->title, focused ? g_theme->text : g_theme->text_muted, 1);

    int32_t bx_cls = w->x + w->w - 34;
    int32_t bx_max = w->x + w->w - 64;
    int32_t bx_min = w->x + w->w - 94;
    int32_t by = w->y + 7;

    draw_win_btn(bx_min, by, 0, (mx >= bx_min && mx <= bx_min + 26 && my >= by && my <= by + 20), focused);
    draw_win_btn(bx_max, by, 1, (mx >= bx_max && mx <= bx_max + 26 && my >= by && my <= by + 20), focused);
    draw_win_btn(bx_cls, by, 2, (mx >= bx_cls && mx <= bx_cls + 26 && my >= by && my <= by + 20), focused);

    switch (w->id) {
        case APP_SYS:      app_system_draw(w, mx, my); break;
        case APP_FILES:    app_files_draw(w, mx, my); break;
        case APP_TASKS:    app_tasks_draw(w); break;
        case APP_TERM:     app_term_draw(w, focused, mx, my); break;
        case APP_LOGS:     app_logs_draw(w, mx, my); break;
        case APP_CALC:     app_calc_draw(w, mx, my); break;
        case APP_NOTES:    app_notes_draw(w, focused, mx, my); break;
        case APP_CLOCK:    app_clock_draw(w); break;
        case APP_SETTINGS: app_settings_draw(w, mx, my); break;
        default: break;
    }

    draw_round_rect_border(w->x, w->y, w->w, w->h, r,
                           focused ? g_theme->border_focus : g_theme->border,
                           focused ? (g_theme->dark ? 150 : 120) : 200);
}

void draw_dock_and_tray(int32_t mx, int32_t my) {
    int32_t dx = dock_x();
    int32_t dy = dock_y();
    int32_t dw = dock_w();
    int32_t focused = gui_top_open_win();

    draw_soft_shadow(dx, dy, dw, DOCK_HEIGHT, 16, true);
    fill_round_rect(dx, dy, dw, DOCK_HEIGHT, 16, g_theme->dock_bg, g_theme->dock_alpha);
    draw_round_rect_border(dx, dy, dw, DOCK_HEIGHT, 16, g_theme->highlight, g_theme->dark ? 70 : 185);

    int32_t sx = dx + 8;
    bool h_start = (mx >= sx && mx <= sx + 38 && my >= dy + 6 && my <= dy + 44);
    if (g_start_open || h_start) {
        fill_round_rect(sx, dy + 6, 38, 38, 10,
                        g_start_open ? g_theme->accent_soft : g_theme->card_hover, 220);
    }
    draw_oxpid_logo(sx + 10, dy + 16, 8, g_theme->accent, g_theme->accent_alt);

    fill_rect_alpha(dx + 52, dy + 12, 1, 26, g_theme->border, 190);

    for (int i = 0; i < WIN_COUNT; i++) {
        int32_t bx = dx + 59 + i * 40;
        bool hover = (mx >= bx && mx <= bx + 36 && my >= dy + 6 && my <= dy + 44);
        bool is_focus = (i == focused);
        int32_t lift = hover ? -3 : 0;

        if (is_focus || hover) {
            fill_round_rect(bx, dy + 6, 36, 36, 9,
                            is_focus ? g_theme->accent_soft : g_theme->card_hover,
                            is_focus ? 185 : 130);
        }
        draw_app_icon(i, bx + 4, dy + 10 + lift, 28);
        if (g_wins[i].open) {
            int32_t iw = is_focus ? 14 : 6;
            fill_round_rect(bx + (36 - iw) / 2, dy + 43, iw, 3, 1,
                            is_focus ? g_theme->accent : g_theme->text_muted, 255);
        }
    }

    fill_rect_alpha(dx + 423, dy + 12, 1, 26, g_theme->border, 190);

    int32_t th_x = dx + 430;
    bool h_th = (mx >= th_x && mx <= th_x + 32 && my >= dy + 9 && my <= dy + 41);
    if (h_th) fill_round_rect(th_x, dy + 9, 32, 32, 8, g_theme->card_hover, 220);
    draw_theme_icon(th_x + 16, dy + 25, g_theme->dark, g_theme->dark ? 0xFBBF24u : 0xD97706u);

    int32_t wp_x = dx + 465;
    bool h_wp = (mx >= wp_x && mx <= wp_x + 32 && my >= dy + 9 && my <= dy + 41);
    if (h_wp) fill_round_rect(wp_x, dy + 9, 32, 32, 8, g_theme->card_hover, 220);
    uint32_t wc = (g_wall_id == WALL_MIDNIGHT) ? 0x38BDF8u :
                  (g_wall_id == WALL_AURORA)   ? 0x34D399u :
                  (g_wall_id == WALL_HORIZON)  ? 0xA78BFAu : 0xF97316u;
    fill_circle_aa(wp_x + 16, dy + 25, 7, wc, 255);
    fill_circle_aa(wp_x + 13, dy + 22, 3, 0xFFFFFFu, 150);

    /* Right floating system tray pill */
    int32_t tw = 166;
    int32_t tx = (int32_t)FB_WIDTH - tw - 14;
    draw_soft_shadow(tx, dy + 3, tw, DOCK_HEIGHT - 6, 14, false);
    fill_round_rect(tx, dy + 3, tw, DOCK_HEIGHT - 6, 14, g_theme->dock_bg, g_theme->dock_alpha);
    draw_round_rect_border(tx, dy + 3, tw, DOCK_HEIGHT - 6, 14, g_theme->highlight, g_theme->dark ? 65 : 180);

    uint32_t tf = pmm_total_frames();
    uint32_t uf = pmm_used_frames();
    uint32_t pct = (tf > 0) ? (uf * 100u) / tf : 0;
    draw_text(tx + 12, dy + 14, "RAM", g_theme->text_dim, 1);
    fill_round_rect(tx + 12, dy + 27, 38, 6, 3, g_theme->border, 170);
    int32_t rfw = (int32_t)((pct * 38u) / 100u);
    if (rfw < 5) rfw = 5;
    fill_round_rect(tx + 12, dy + 27, rfw, 6, 3, g_theme->ok, 255);

    fill_rect_alpha(tx + 60, dy + 12, 1, 26, g_theme->border, 190);
    char clk[16], dt[16];
    format_ist_time(clk, false);
    format_ist_date(dt);
    draw_text(tx + 72, dy + 13, clk, g_theme->text, 1);
    draw_text(tx + 72, dy + 27, dt, g_theme->text_muted, 1);
}

bool handle_dock_click(int32_t mx, int32_t my) {
    int32_t dx = dock_x();
    int32_t dy = dock_y();
    int32_t dw = dock_w();
    if (mx < dx || mx > dx + dw || my < dy || my > dy + DOCK_HEIGHT) return false;

    if (mx >= dx + 8 && mx <= dx + 46) {
        g_start_open = !g_start_open;
    } else if (mx >= dx + 430 && mx <= dx + 462) {
        gui_toggle_theme();
    } else if (mx >= dx + 465 && mx <= dx + 497) {
        gui_set_wallpaper((g_wall_id + 1) % WALL_COUNT);
    } else {
        g_start_open = false;
        for (int i = 0; i < WIN_COUNT; i++) {
            int32_t bx = dx + 59 + i * 40;
            if (mx >= bx && mx <= bx + 36) {
                if (g_wins[i].open && !g_wins[i].minimized && gui_top_open_win() == i) {
                    g_wins[i].minimized = true;
                } else {
                    gui_open_app(i);
                }
                break;
            }
        }
    }
    return true;
}

void draw_start_menu(int32_t mx, int32_t my) {
    if (!g_start_open) return;
    int32_t sw = 540, sh = 356;
    int32_t sx = ((int32_t)FB_WIDTH - sw) / 2;
    int32_t sy = dock_y() - sh - 12;

    draw_soft_shadow(sx, sy, sw, sh, 16, true);
    fill_round_rect(sx, sy, sw, sh, 16, g_theme->menu_bg, g_theme->menu_alpha);
    draw_round_rect_border(sx, sy, sw, sh, 16, g_theme->highlight, g_theme->dark ? 80 : 190);

    draw_oxpid_logo(sx + 20, sy + 16, 9, g_theme->accent, g_theme->accent_alt);
    draw_text(sx + 50, sy + 16, "OXPID OS 1.8", g_theme->text, 1);
    draw_text(sx + 50, sy + 30, "root@oxpid | Live x86 Kernel", g_theme->text_muted, 1);

    bool h_th = (mx >= sx + sw - 124 && mx <= sx + sw - 20 && my >= sy + 16 && my <= sy + 42);
    fill_round_rect(sx + sw - 124, sy + 16, 104, 26, 13,
                    h_th ? g_theme->accent_soft : g_theme->card_bg, 255);
    draw_round_rect_border(sx + sw - 124, sy + 16, 104, 26, 13, g_theme->border, 190);
    draw_text_centered(sx + sw - 72, sy + 25, g_theme->name, g_theme->text, 1);

    fill_rect_alpha(sx + 20, sy + 52, sw - 40, 1, g_theme->border, 180);

    /* 3x3 App grid */
    for (int i = 0; i < WIN_COUNT; i++) {
        int col = i % 3;
        int row = i / 3;
        int32_t bx = sx + 20 + col * 170;
        int32_t by = sy + 64 + row * 60;
        bool hov = (mx >= bx && mx <= bx + 160 && my >= by && my <= by + 52);
        fill_round_rect(bx, by, 160, 52, 10, hov ? g_theme->accent_soft : g_theme->card_bg, 255);
        draw_round_rect_border(bx, by, 160, 52, 10, hov ? g_theme->accent : g_theme->border, hov ? 160 : 120);
        draw_app_icon(i, bx + 10, by + 10, 32);
        draw_text(bx + 50, by + 14, g_wins[i].short_name, g_theme->text, 1);
        draw_text_trunc(bx + 50, by + 30, 13, g_wins[i].desc, g_theme->text_dim);
    }

    /* Wallpaper strip */
    int32_t wy = sy + 254;
    draw_text(sx + 22, wy + 8, "WALLPAPER", g_theme->text_dim, 1);
    static const uint32_t wc[4] = { 0x0EA5E9u, 0x10B981u, 0xA78BFAu, 0xF97316u };
    for (int i = 0; i < WALL_COUNT; i++) {
        int32_t bx = sx + 112 + i * 102;
        bool active = (g_wall_id == i);
        bool hov = (mx >= bx && mx <= bx + 96 && my >= wy && my <= wy + 26);
        fill_round_rect(bx, wy, 96, 26, 13,
                        active ? g_theme->accent_soft : (hov ? g_theme->card_hover : g_theme->card_bg), 255);
        draw_round_rect_border(bx, wy, 96, 26, 13, active ? g_theme->accent : g_theme->border, 190);
        fill_circle_aa(bx + 13, wy + 13, 5, wc[i], 255);
        draw_text_trunc(bx + 23, wy + 9, 8, gui_wallpaper_name(i), g_theme->text);
    }

    /* Footer */
    fill_rect_alpha(sx, sy + sh - 52, sw, 1, g_theme->border, 190);
    bool h_reb  = (mx >= sx + 20 && mx <= sx + 110 && my >= sy + sh - 39 && my <= sy + sh - 11);
    bool h_off  = (mx >= sx + 120 && mx <= sx + 222 && my >= sy + sh - 39 && my <= sy + sh - 11);
    bool h_exit = (mx >= sx + sw - 114 && mx <= sx + sw - 20 && my >= sy + sh - 39 && my <= sy + sh - 11);

    fill_round_rect(sx + 20, sy + sh - 39, 90, 28, 8, h_reb ? g_theme->card_hover : g_theme->card_bg, 255);
    draw_round_rect_border(sx + 20, sy + sh - 39, 90, 28, 8, g_theme->border, 180);
    draw_text_centered(sx + 65, sy + sh - 29, "Reboot", g_theme->text, 1);

    fill_round_rect(sx + 120, sy + sh - 39, 102, 28, 8, h_off ? g_theme->card_hover : g_theme->card_bg, 255);
    draw_round_rect_border(sx + 120, sy + sh - 39, 102, 28, 8, g_theme->border, 180);
    draw_text_centered(sx + 171, sy + sh - 29, "Power Off", g_theme->warn, 1);

    fill_round_rect(sx + sw - 114, sy + sh - 39, 94, 28, 8,
                    h_exit ? g_theme->danger : (g_theme->dark ? 0x3F1D24u : 0xFEE2E2u), 255);
    draw_text_centered(sx + sw - 67, sy + sh - 29, "Exit GUI",
                       h_exit ? 0xFFFFFFu : (g_theme->dark ? 0xFCA5A5u : 0x991B1Bu), 1);
}

bool handle_start_menu_click(int32_t mx, int32_t my) {
    if (!g_start_open) return false;
    int32_t sw = 540, sh = 356;
    int32_t sx = ((int32_t)FB_WIDTH - sw) / 2;
    int32_t sy = dock_y() - sh - 12;
    if (mx < sx || mx > sx + sw || my < sy || my > sy + sh) return false;

    if (mx >= sx + sw - 124 && mx <= sx + sw - 20 && my >= sy + 16 && my <= sy + 42) {
        gui_set_theme((g_theme_id + 1) % THEME_COUNT);
    } else if (mx >= sx + sw - 114 && mx <= sx + sw - 20 && my >= sy + sh - 39 && my <= sy + sh - 11) {
        g_desktop_running = false;
    } else if (mx >= sx + 20 && mx <= sx + 110 && my >= sy + sh - 39 && my <= sy + sh - 11) {
        outb(0x64, 0xFE);
    } else if (mx >= sx + 120 && mx <= sx + 222 && my >= sy + sh - 39 && my <= sy + sh - 11) {
        outw(0x604, 0x2000);
        g_desktop_running = false;
    } else {
        int32_t wy = sy + 254;
        for (int i = 0; i < WALL_COUNT; i++) {
            int32_t bx = sx + 112 + i * 102;
            if (mx >= bx && mx <= bx + 96 && my >= wy && my <= wy + 26) {
                gui_set_wallpaper(i);
                return true;
            }
        }
        for (int i = 0; i < WIN_COUNT; i++) {
            int32_t bx = sx + 20 + (i % 3) * 170;
            int32_t by = sy + 64 + (i / 3) * 60;
            if (mx >= bx && mx <= bx + 160 && my >= by && my <= by + 52) {
                gui_open_app(i);
                g_start_open = false;
                return true;
            }
        }
    }
    return true;
}

#define CTX_ITEMS 8
static const char *g_ctx_labels[CTX_ITEMS] = {
    "Open Terminal",
    "Open Files",
    "Open Calculator",
    "Open Notes",
    "Open Settings",
    "Cycle Theme",
    "Next Wallpaper",
    "Exit to Shell"
};

void draw_ctx_menu(int32_t mx, int32_t my) {
    if (!g_ctx_open) return;
    int32_t cw = 178, ch = CTX_ITEMS * 26 + 12;
    draw_soft_shadow(g_ctx_x, g_ctx_y, cw, ch, 10, true);
    fill_round_rect(g_ctx_x, g_ctx_y, cw, ch, 10, g_theme->menu_bg, g_theme->menu_alpha);
    draw_round_rect_border(g_ctx_x, g_ctx_y, cw, ch, 10, g_theme->highlight, g_theme->dark ? 80 : 185);

    for (int i = 0; i < CTX_ITEMS; i++) {
        int32_t iy = g_ctx_y + 6 + i * 26;
        bool hov = (mx >= g_ctx_x + 5 && mx <= g_ctx_x + cw - 5 && my >= iy && my <= iy + 24);
        if (hov) {
            fill_round_rect(g_ctx_x + 5, iy, cw - 10, 24, 6,
                            (i == 7) ? g_theme->danger : g_theme->accent_soft, 255);
        }
        uint32_t tc = (i == 7) ? (hov ? 0xFFFFFFu : g_theme->danger)
                    : (hov ? g_theme->accent : g_theme->text);
        draw_text(g_ctx_x + 14, iy + 8, g_ctx_labels[i], tc, 1);
    }
}

bool handle_ctx_menu_click(int32_t mx, int32_t my) {
    if (!g_ctx_open) return false;
    int32_t cw = 178, ch = CTX_ITEMS * 26 + 12;
    bool hit = (mx >= g_ctx_x && mx <= g_ctx_x + cw && my >= g_ctx_y && my <= g_ctx_y + ch);
    if (hit) {
        int idx = (my - (g_ctx_y + 6)) / 26;
        if (idx == 0) gui_open_app(APP_TERM);
        else if (idx == 1) gui_open_app(APP_FILES);
        else if (idx == 2) gui_open_app(APP_CALC);
        else if (idx == 3) gui_open_app(APP_NOTES);
        else if (idx == 4) gui_open_app(APP_SETTINGS);
        else if (idx == 5) gui_set_theme((g_theme_id + 1) % THEME_COUNT);
        else if (idx == 6) gui_set_wallpaper((g_wall_id + 1) % WALL_COUNT);
        else if (idx == 7) g_desktop_running = false;
    }
    g_ctx_open = false;
    return hit;
}
