/*
 * OXPID OS v1.8 - Modular Desktop 2.0 Orchestrator (1024x768x32)
 * Coordinates window z-order, input routing, dirty-frame rendering,
 * and launches all 9 modular apps under gui/apps/.
 */

#include "gui_internal.h"
#include <oxpid/mouse.h>
#include <oxpid/keyboard.h>
#include <oxpid/timer.h>

uint32_t g_backbuf[FB_WIDTH * FB_HEIGHT];
uint32_t g_wallpaper[FB_WIDTH * FB_HEIGHT];
static uint32_t *g_fb = NULL;

struct gui_win g_wins[WIN_COUNT] = {
    { "System - About OXPID OS", "System",   "Hardware info", 104,  48, 416, 404, 104,  48, 416, 404, true,  false, false, false, 0, 0, APP_SYS },
    { "File Explorer",           "Files",    "VFS browser",   536, 128, 470, 428, 536, 128, 470, 428, true,  false, false, false, 0, 0, APP_FILES },
    { "Task Manager",            "Tasks",    "Live scheduler",244, 134, 516, 376, 244, 134, 516, 376, false, false, false, false, 0, 0, APP_TASKS },
    { "Terminal - root@oxpid",   "Terminal", "Bare shell",    170, 198, 628, 396, 170, 198, 628, 396, false, false, false, false, 0, 0, APP_TERM },
    { "Kernel Log (dmesg)",      "Logs",     "dmesg buffer",  256, 118, 588, 408, 256, 118, 588, 408, false, false, false, false, 0, 0, APP_LOGS },
    { "Calculator",              "Calc",     "Int math",      376, 160, 268, 336, 376, 160, 268, 336, false, false, false, false, 0, 0, APP_CALC },
    { "Notes - /tmp/notes.txt",  "Notes",    "Text editor",   264, 152, 488, 356, 264, 152, 488, 356, false, false, false, false, 0, 0, APP_NOTES },
    { "Clock & Calendar",        "Clock",    "IST & month",   248, 156, 520, 326, 248, 156, 520, 326, false, false, false, false, 0, 0, APP_CLOCK },
    { "Settings",                "Settings", "Themes & disk", 242, 136, 520, 398, 242, 136, 520, 398, false, false, false, false, 0, 0, APP_SETTINGS }
};

int g_zorder[WIN_COUNT] = { 2, 3, 4, 5, 6, 7, 8, 0, 1 };
bool g_start_open = false;
bool g_ctx_open = false;
int32_t g_ctx_x = 0;
int32_t g_ctx_y = 0;
int g_selected_icon = -1;
bool g_desktop_running = true;

static uint32_t g_last_click_tick = 0;
static int g_last_click_win = -1;

void gui_bring_to_front(int id) {
    int pos = -1;
    for (int i = 0; i < WIN_COUNT; i++) {
        if (g_zorder[i] == id) { pos = i; break; }
    }
    if (pos < 0 || pos == WIN_COUNT - 1) return;
    for (int i = pos; i < WIN_COUNT - 1; i++) g_zorder[i] = g_zorder[i + 1];
    g_zorder[WIN_COUNT - 1] = id;
}

int gui_top_open_win(void) {
    for (int i = WIN_COUNT - 1; i >= 0; i--) {
        int id = g_zorder[i];
        if (g_wins[id].open && !g_wins[id].minimized) return id;
    }
    return -1;
}

void gui_toggle_maximize(struct gui_win *w) {
    if (!w->maximized) {
        w->rx = w->x; w->ry = w->y; w->rw = w->w; w->rh = w->h;
        w->x = 0; w->y = TOPBAR_H + 1;
        w->w = (int32_t)FB_WIDTH;
        w->h = dock_y() - TOPBAR_H - 5;
        w->maximized = true;
    } else {
        w->x = w->rx; w->y = w->ry; w->w = w->rw; w->h = w->rh;
        w->maximized = false;
    }
}

void gui_open_app(int id) {
    if (id < 0 || id >= WIN_COUNT) return;
    g_wins[id].open = true;
    g_wins[id].minimized = false;
    gui_bring_to_front(id);
    if (id == APP_FILES) app_files_refresh();
    if (id == APP_LOGS) app_logs_refresh();
}

static void handle_window_click(struct gui_win *w, int32_t mx, int32_t my) {
    if (my <= w->y + TITLE_H) {
        int32_t bx_cls = w->x + w->w - 34;
        int32_t bx_max = w->x + w->w - 64;
        int32_t bx_min = w->x + w->w - 94;
        if (mx >= bx_cls && mx <= bx_cls + 26) {
            w->open = false;
        } else if (mx >= bx_max && mx <= bx_max + 26) {
            gui_toggle_maximize(w);
        } else if (mx >= bx_min && mx <= bx_min + 26) {
            w->minimized = true;
        } else {
            uint32_t now = timer_ticks();
            if (g_last_click_win == w->id && (now - g_last_click_tick) < 35u) {
                gui_toggle_maximize(w);
                g_last_click_win = -1;
            } else {
                g_last_click_win = w->id;
                g_last_click_tick = now;
                if (!w->maximized) {
                    w->dragging = true;
                    w->drag_dx = mx - w->x;
                    w->drag_dy = my - w->y;
                }
            }
        }
        return;
    }

    switch (w->id) {
        case APP_SYS:      app_system_click(w, mx, my); break;
        case APP_FILES:    app_files_click(w, mx, my); break;
        case APP_TERM:     app_term_click(w, mx, my); break;
        case APP_LOGS:     app_logs_click(w, mx, my); break;
        case APP_CALC:     app_calc_click(w, mx, my); break;
        case APP_NOTES:    app_notes_click(w, mx, my); break;
        case APP_SETTINGS: app_settings_click(w, mx, my); break;
        default: break;
    }
}

void oxpid_desktop_run(void) {
    if (!vbe_init(FB_WIDTH, FB_HEIGHT, 32)) return;
    g_fb = vbe_get_fb();
    mouse_init((int32_t)FB_WIDTH, (int32_t)FB_HEIGHT);

    app_system_init();
    gui_build_wallpaper(g_wall_id);
    app_files_init();
    app_tasks_init();
    app_term_init();
    app_logs_init();
    app_calc_init();
    app_notes_init();

    bool prev_left = false;
    bool prev_right = false;
    int32_t prev_mx = -1, prev_my = -1;
    uint32_t prev_blink = 0xFFFFFFFFu;
    uint32_t prev_sec = 0xFFFFFFFFu;
    bool dirty = true;
    g_desktop_running = true;

    while (g_desktop_running) {
        struct mouse_state ms;
        mouse_get_state(&ms);

        bool clicked  = (ms.left && !prev_left);
        bool released = (!ms.left && prev_left);
        bool rclicked = (ms.right && !prev_right);
        prev_left = ms.left;
        prev_right = ms.right;

        if (ms.x != prev_mx || ms.y != prev_my) {
            prev_mx = ms.x; prev_my = ms.y;
            dirty = true;
        }

        uint32_t cur_sec = timer_seconds();
        uint32_t cur_blink = (timer_ticks() / 50u) & 1u;
        if (cur_sec != prev_sec) {
            prev_sec = cur_sec;
            app_tasks_sample();
            dirty = true;
        }
        if (cur_blink != prev_blink) {
            prev_blink = cur_blink;
            int top = gui_top_open_win();
            if (top == APP_TERM || top == APP_NOTES) dirty = true;
        }

        if (rclicked) {
            dirty = true;
            g_start_open = false;
            g_ctx_x = ms.x;
            g_ctx_y = ms.y;
            if (g_ctx_x + 178 > (int32_t)FB_WIDTH - 4) g_ctx_x = (int32_t)FB_WIDTH - 182;
            if (g_ctx_y + 220 > dock_y() - 4)          g_ctx_y = dock_y() - 224;
            if (g_ctx_x < 4) g_ctx_x = 4;
            if (g_ctx_y < TOPBAR_H + 4) g_ctx_y = TOPBAR_H + 4;
            g_ctx_open = true;
        }

        if (clicked) {
            dirty = true;
            bool handled = handle_ctx_menu_click(ms.x, ms.y);
            if (!handled) handled = handle_start_menu_click(ms.x, ms.y);
            if (!handled) handled = handle_dock_click(ms.x, ms.y);
            if (!handled) handled = handle_topbar_click(ms.x, ms.y);

            if (!handled) {
                g_start_open = false;
                for (int zi = WIN_COUNT - 1; zi >= 0; zi--) {
                    struct gui_win *w = &g_wins[g_zorder[zi]];
                    if (!w->open || w->minimized) continue;
                    if (ms.x >= w->x && ms.x <= w->x + w->w &&
                        ms.y >= w->y && ms.y <= w->y + w->h) {
                        gui_bring_to_front(w->id);
                        g_selected_icon = -1;
                        handle_window_click(w, ms.x, ms.y);
                        handled = true;
                        break;
                    }
                }
            }

            if (!handled && !handle_desktop_icon_click(ms.x, ms.y)) {
                g_selected_icon = -1;
            }
        }

        if (released) {
            for (int i = 0; i < WIN_COUNT; i++) g_wins[i].dragging = false;
            dirty = true;
        }

        for (int i = 0; i < WIN_COUNT; i++) {
            if (g_wins[i].dragging) {
                int32_t nx = ms.x - g_wins[i].drag_dx;
                int32_t ny = ms.y - g_wins[i].drag_dy;
                if (nx < -g_wins[i].w + 120) nx = -g_wins[i].w + 120;
                if (nx > (int32_t)FB_WIDTH - 120) nx = (int32_t)FB_WIDTH - 120;
                if (ny < TOPBAR_H + 1) ny = TOPBAR_H + 1;
                if (ny > dock_y() - TITLE_H) ny = dock_y() - TITLE_H;
                if (nx != g_wins[i].x || ny != g_wins[i].y) {
                    g_wins[i].x = nx;
                    g_wins[i].y = ny;
                    dirty = true;
                }
            }
        }

        char kc;
        while (keyboard_try_getchar(&kc)) {
            dirty = true;
            if (kc == 27) {
                if (g_ctx_open) g_ctx_open = false;
                else if (g_start_open) g_start_open = false;
                else g_desktop_running = false;
            } else {
                int top = gui_top_open_win();
                if (top == APP_TERM)       app_term_key(kc);
                else if (top == APP_NOTES) app_notes_key(kc);
                else if (top == APP_CALC)  app_calc_key(kc);
                else if (kc == '\t') {
                    for (int step = 0; step < WIN_COUNT; step++) {
                        int id = g_zorder[0];
                        gui_bring_to_front(id);
                        if (g_wins[id].open && !g_wins[id].minimized) break;
                    }
                } else if (kc == 'q') {
                    g_desktop_running = false;
                }
            }
        }

        if (dirty) {
            dirty = false;
            int focused = gui_top_open_win();
            memcpy32(g_backbuf, g_wallpaper, FB_WIDTH * FB_HEIGHT);
            draw_desktop_icons(ms.x, ms.y);
            for (int zi = 0; zi < WIN_COUNT; zi++) {
                int id = g_zorder[zi];
                draw_window(&g_wins[id], (id == focused), ms.x, ms.y);
            }
            draw_topbar(ms.x, ms.y);
            draw_start_menu(ms.x, ms.y);
            draw_dock_and_tray(ms.x, ms.y);
            draw_ctx_menu(ms.x, ms.y);
            draw_cursor(ms.x, ms.y);
            memcpy32(g_fb, g_backbuf, FB_WIDTH * FB_HEIGHT);
        }

        __asm__ volatile ("hlt");
    }
}
