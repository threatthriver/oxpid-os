#include "../gui_internal.h"
#include <oxpid/string.h>

static int32_t g_acc = 0;
static int32_t g_cur = 0;
static char    g_op = 0;
static bool    g_new_entry = true;
static bool    g_err = false;
static char    g_expr[32] = "";

static const char *CALC_KEYS[5][4] = {
    { "C",  "<-", "%", "/" },
    { "7",  "8",  "9", "*" },
    { "4",  "5",  "6", "-" },
    { "1",  "2",  "3", "+" },
    { "+/-","0",  "00","=" }
};

void app_calc_init(void) {
    g_acc = 0;
    g_cur = 0;
    g_op = 0;
    g_new_entry = true;
    g_err = false;
    g_expr[0] = '\0';
}

static void calc_apply(void) {
    if (g_op == '+') g_acc += g_cur;
    else if (g_op == '-') g_acc -= g_cur;
    else if (g_op == '*') g_acc *= g_cur;
    else if (g_op == '/') {
        if (g_cur == 0) { g_err = true; return; }
        g_acc /= g_cur;
    } else if (g_op == '%') {
        if (g_cur == 0) { g_err = true; return; }
        g_acc %= g_cur;
    } else {
        g_acc = g_cur;
    }
    g_cur = g_acc;
}

static void calc_press(const char *k) {
    if (strcmp(k, "C") == 0) {
        app_calc_init();
        return;
    }
    if (g_err) return;

    if (strcmp(k, "<-") == 0) {
        if (!g_new_entry) g_cur /= 10;
        return;
    }
    if (strcmp(k, "+/-") == 0) {
        g_cur = -g_cur;
        return;
    }
    if (strcmp(k, "00") == 0) {
        if (!g_new_entry && g_cur < 10000000 && g_cur > -10000000) g_cur *= 100;
        return;
    }
    if (k[0] >= '0' && k[0] <= '9' && k[1] == '\0') {
        int32_t d = (int32_t)(k[0] - '0');
        if (g_new_entry) {
            g_cur = d;
            g_new_entry = false;
        } else if (g_cur < 100000000 && g_cur > -100000000) {
            g_cur = (g_cur >= 0) ? (g_cur * 10 + d) : (g_cur * 10 - d);
        }
        return;
    }
    if (strcmp(k, "=") == 0) {
        if (g_op) {
            calc_apply();
            g_op = 0;
            g_expr[0] = '\0';
            g_new_entry = true;
        }
        return;
    }
    if (k[0] == '+' || k[0] == '-' || k[0] == '*' || k[0] == '/' || k[0] == '%') {
        if (g_op && !g_new_entry) {
            calc_apply();
        } else {
            g_acc = g_cur;
        }
        g_op = k[0];
        g_new_entry = true;
        char num[16];
        int_to_str(g_acc, num);
        str_cpy(g_expr, num);
        char op_s[4] = { ' ', g_op, '\0', '\0' };
        str_cat(g_expr, op_s, sizeof(g_expr));
    }
}

void app_calc_draw(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 12;
    int32_t cy = w->y + TITLE_H + 10;
    int32_t cw = w->w - 24;

    /* Display panel */
    fill_round_rect(cx, cy, cw, 64, 10, g_theme->sidebar_bg, 255);
    draw_round_rect_border(cx, cy, cw, 64, 10, g_theme->border, 200);
    if (g_expr[0]) {
        draw_text(cx + cw - text_width(g_expr, 1) - 12, cy + 12, g_expr, g_theme->text_dim, 1);
    }
    char disp[24];
    if (g_err) str_cpy(disp, "Error");
    else int_to_str(g_cur, disp);
    draw_text(cx + cw - text_width(disp, 2) - 12, cy + 32, disp, g_theme->text, 2);

    /* 5x4 keypad */
    int32_t gy = cy + 76;
    int32_t gap = 6;
    int32_t bw = (cw - gap * 3) / 4;
    int32_t bh = 38;

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 4; c++) {
            int32_t bx = cx + c * (bw + gap);
            int32_t by = gy + r * (bh + gap);
            const char *lbl = CALC_KEYS[r][c];
            bool hov = (mx >= bx && mx <= bx + bw && my >= by && my <= by + bh);
            bool is_eq = (r == 4 && c == 3);
            bool is_op = (c == 3 && !is_eq) || (r == 0 && c == 2);
            bool is_clr = (r == 0 && c == 0);

            uint32_t bg = is_eq ? g_theme->accent
                        : is_op ? g_theme->accent_soft
                        : is_clr ? (g_theme->dark ? 0x3F1D24u : 0xFEE2E2u)
                        : (hov ? g_theme->card_hover : g_theme->card_bg);
            uint32_t fg = is_eq ? 0x0B1120u
                        : is_op ? g_theme->accent
                        : is_clr ? g_theme->danger
                        : g_theme->text;

            fill_round_rect(bx, by, bw, bh, 8, bg, 255);
            draw_round_rect_border(bx, by, bw, bh, 8, hov ? g_theme->accent : g_theme->border, hov ? 220 : 140);
            draw_text_centered(bx + bw / 2, by + bh / 2 - 4, lbl, fg, 1);
        }
    }
}

void app_calc_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 12;
    int32_t cy = w->y + TITLE_H + 10;
    int32_t cw = w->w - 24;
    int32_t gy = cy + 76;
    int32_t gap = 6;
    int32_t bw = (cw - gap * 3) / 4;
    int32_t bh = 38;

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 4; c++) {
            int32_t bx = cx + c * (bw + gap);
            int32_t by = gy + r * (bh + gap);
            if (mx >= bx && mx <= bx + bw && my >= by && my <= by + bh) {
                calc_press(CALC_KEYS[r][c]);
                return;
            }
        }
    }
}

void app_calc_key(char kc) {
    char s[2] = { kc, '\0' };
    if (kc == '\n' || kc == '\r' || kc == '=') calc_press("=");
    else if (kc == '\b') calc_press("<-");
    else if (kc == 'c' || kc == 'C') calc_press("C");
    else if ((kc >= '0' && kc <= '9') || kc == '+' || kc == '-' || kc == '*' || kc == '/' || kc == '%') {
        calc_press(s);
    }
}
