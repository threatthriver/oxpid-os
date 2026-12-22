#include "../gui_internal.h"
#include <oxpid/rtc.h>
#include <oxpid/string.h>

/* 60-step unit circle table scaled by 1000 (0 = 12 o'clock, clockwise) */
static const int16_t SIN60[60] = {
       0,  105,  208,  309,  407,  500,  588,  669,  743,  809,
     866,  914,  951,  978,  995, 1000,  995,  978,  951,  914,
     866,  809,  743,  669,  588,  500,  407,  309,  208,  105,
       0, -105, -208, -309, -407, -500, -588, -669, -743, -809,
    -866, -914, -951, -978, -995,-1000, -995, -978, -951, -914,
    -866, -809, -743, -669, -588, -500, -407, -309, -208, -105
};

static const int16_t COS60[60] = {
    -1000,-995, -978, -951, -914, -866, -809, -743, -669, -588,
     -500,-407, -309, -208, -105,    0,  105,  208,  309,  407,
      500, 588,  669,  743,  809,  866,  914,  951,  978,  995,
     1000, 995,  978,  951,  914,  866,  809,  743,  669,  588,
      500, 407,  309,  208,  105,    0, -105, -208, -309, -407,
     -500,-588, -669, -743, -809, -866, -914, -951, -978, -995
};

static const char *MONTHS[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

static int days_in_month(int m, int y) {
    static const int d[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if (m < 1 || m > 12) return 30;
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))) return 29;
    return d[m - 1];
}

/* Sakamoto weekday algorithm: 0=Sun..6=Sat */
static int weekday_of(int y, int m, int d) {
    static const int t[12] = { 0,3,2,5,0,3,5,1,4,6,2,4 };
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

void app_clock_draw(const struct gui_win *w) {
    struct rtc_time t;
    rtc_read_ist(&t);

    /* Left: Analog clock */
    int32_t cx = w->x + 116;
    int32_t cy = w->y + TITLE_H + 104;
    int32_t r  = 80;

    fill_circle_aa(cx, cy, r + 4, g_theme->border, 210);
    fill_circle_aa(cx, cy, r, g_theme->sidebar_bg, 255);
    draw_circle_outline(cx, cy, r, g_theme->accent, 140);

    for (int i = 0; i < 60; i++) {
        int32_t x1 = cx + (SIN60[i] * (r - 6)) / 1000;
        int32_t y1 = cy + (COS60[i] * (r - 6)) / 1000;
        if (i % 5 == 0) {
            int32_t x0 = cx + (SIN60[i] * (r - 14)) / 1000;
            int32_t y0 = cy + (COS60[i] * (r - 14)) / 1000;
            draw_thick_line(x0, y0, x1, y1, g_theme->text);
        } else {
            put_px(x1, y1, g_theme->text_dim);
        }
    }

    int hi = ((int)(t.hour % 12) * 5 + (int)(t.minute / 12)) % 60;
    int mi = (int)(t.minute % 60);
    int si = (int)(t.second % 60);

    draw_thick_line(cx, cy, cx + (SIN60[hi] * 42) / 1000, cy + (COS60[hi] * 42) / 1000, g_theme->text);
    draw_thick_line(cx, cy, cx + (SIN60[mi] * 58) / 1000, cy + (COS60[mi] * 58) / 1000, g_theme->accent);
    draw_line(cx, cy, cx + (SIN60[si] * 66) / 1000, cy + (COS60[si] * 66) / 1000, g_theme->danger);
    fill_circle_aa(cx, cy, 4, g_theme->accent, 255);

    /* Digital time readout */
    char dig[16];
    dig[0] = (char)('0' + (t.hour / 10));
    dig[1] = (char)('0' + (t.hour % 10));
    dig[2] = ':';
    dig[3] = (char)('0' + (t.minute / 10));
    dig[4] = (char)('0' + (t.minute % 10));
    dig[5] = ':';
    dig[6] = (char)('0' + (t.second / 10));
    dig[7] = (char)('0' + (t.second % 10));
    dig[8] = '\0';
    draw_text_centered(cx, cy + r + 18, dig, g_theme->text, 2);
    draw_text_centered(cx, cy + r + 40, "India Standard Time (IST)", g_theme->text_dim, 1);

    /* Right: Calendar grid */
    int32_t cal_x = w->x + 224;
    int32_t cal_y = w->y + TITLE_H + 18;
    int32_t cal_w = w->w - 242;
    int32_t cal_h = w->h - TITLE_H - 34;

    fill_round_rect(cal_x, cal_y, cal_w, cal_h, 10, g_theme->card_bg, 255);
    draw_round_rect_border(cal_x, cal_y, cal_w, cal_h, 10, g_theme->border, 190);

    int m = (t.month >= 1 && t.month <= 12) ? (int)t.month : 1;
    int y = (int)t.year;
    char hdr[32], ys[12];
    str_cpy(hdr, MONTHS[m - 1]);
    str_cat(hdr, " ", sizeof(hdr));
    uint_to_str((uint32_t)y, ys);
    str_cat(hdr, ys, sizeof(hdr));
    draw_text_centered(cal_x + cal_w / 2, cal_y + 14, hdr, g_theme->accent, 1);

    static const char *wd[7] = { "S", "M", "T", "W", "T", "F", "S" };
    int32_t cell_w = (cal_w - 20) / 7;
    int32_t gx = cal_x + 10;
    int32_t gy = cal_y + 38;
    for (int i = 0; i < 7; i++) {
        draw_text_centered(gx + i * cell_w + cell_w / 2, gy, wd[i], g_theme->text_dim, 1);
    }

    int first_wd = weekday_of(y, m, 1);
    int dim = days_in_month(m, y);
    int row = 0, col = first_wd;
    for (int d = 1; d <= dim; d++) {
        int32_t dx = gx + col * cell_w;
        int32_t dy = gy + 20 + row * 28;
        bool today = (d == (int)t.day);
        if (today) {
            fill_round_rect(dx + 2, dy - 4, cell_w - 4, 22, 6, g_theme->accent, 255);
        }
        char ds[4];
        uint_to_str((uint32_t)d, ds);
        draw_text_centered(dx + cell_w / 2, dy + 3, ds, today ? 0x0B1120u : g_theme->text, 1);
        col++;
        if (col == 7) { col = 0; row++; }
    }
}
