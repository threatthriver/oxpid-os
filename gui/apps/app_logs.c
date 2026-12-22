#include "../gui_internal.h"
#include <oxpid/log.h>

static char g_log_buf[2048];

void app_logs_refresh(void) {
    klog_read(g_log_buf, sizeof(g_log_buf));
}

void app_logs_init(void) {
    app_logs_refresh();
}

void app_logs_draw(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t tx = w->x + 12;
    int32_t ty = w->y + TITLE_H + 8;
    int32_t tw = w->w - 24;
    int32_t th = w->h - TITLE_H - 20;

    draw_text(tx + 4, ty + 6, "Kernel Ring Buffer (dmesg)", g_theme->text_muted, 1);

    int32_t rx = tx + tw - 76;
    bool h_ref = (mx >= rx && mx <= rx + 76 && my >= ty && my <= ty + 22);
    fill_round_rect(rx, ty, 76, 22, 6, h_ref ? g_theme->accent_soft : g_theme->card_bg, 255);
    draw_round_rect_border(rx, ty, 76, 22, 6, h_ref ? g_theme->accent : g_theme->border, 190);
    draw_text_centered(rx + 38, ty + 7, "Refresh", h_ref ? g_theme->accent : g_theme->text_muted, 1);

    int32_t by = ty + 28;
    int32_t bh = th - 28;
    fill_round_rect(tx, by, tw, bh, 8, 0x0A0F1Cu, 255);
    draw_round_rect_border(tx, by, tw, bh, 8, 0x1E293Bu, 255);
    draw_text_tail(tx + 12, by + 10, tw - 24, bh - 18, g_log_buf, 0xCBD5E1u, true);
}

void app_logs_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t tx = w->x + 12;
    int32_t ty = w->y + TITLE_H + 8;
    int32_t tw = w->w - 24;
    int32_t rx = tx + tw - 76;
    if (mx >= rx && mx <= rx + 76 && my >= ty && my <= ty + 22) {
        app_logs_refresh();
    }
}
