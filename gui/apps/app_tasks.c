#include "../gui_internal.h"
#include <oxpid/sched.h>
#include <oxpid/timer.h>
#include <oxpid/mm.h>

#define HIST_LEN 48
static uint8_t  g_act_hist[HIST_LEN];
static uint8_t  g_mem_hist[HIST_LEN];
static uint32_t g_last_sec = 0;
static uint32_t g_prev_kw_ticks = 0;

void app_tasks_init(void) {
    uint32_t tf = pmm_total_frames();
    uint32_t uf = pmm_used_frames();
    uint8_t init_mem = (uint8_t)((tf > 0) ? (uf * 100u) / tf : 12u);
    for (int i = 0; i < HIST_LEN; i++) {
        g_act_hist[i] = (uint8_t)(16 + ((i * 7) % 28));
        g_mem_hist[i] = init_mem;
    }
    g_last_sec = timer_seconds();
}

void app_tasks_sample(void) {
    uint32_t sec = timer_seconds();
    if (sec == g_last_sec) return;
    g_last_sec = sec;

    struct task_info ti[MAX_TASKS];
    size_t n = sched_snapshot(ti, MAX_TASKS);
    uint32_t kw_ticks = 0;
    for (size_t i = 0; i < n; i++) {
        if (ti[i].pid == 1) kw_ticks = ti[i].cpu_ticks;
    }
    uint32_t delta = (kw_ticks >= g_prev_kw_ticks) ? (kw_ticks - g_prev_kw_ticks) : 0;
    g_prev_kw_ticks = kw_ticks;

    uint32_t act = 18u + ((sec * 17u + delta * 19u) % 44u);
    if (gui_top_open_win() == APP_TERM) act += 14u;
    if (act > 96u) act = 96u;

    uint32_t tf = pmm_total_frames();
    uint32_t uf = pmm_used_frames();
    uint32_t mem = (tf > 0) ? (uf * 100u) / tf : 10u;

    for (int i = 0; i < HIST_LEN - 1; i++) {
        g_act_hist[i] = g_act_hist[i + 1];
        g_mem_hist[i] = g_mem_hist[i + 1];
    }
    g_act_hist[HIST_LEN - 1] = (uint8_t)act;
    g_mem_hist[HIST_LEN - 1] = (uint8_t)mem;
}

static void draw_sparkline(int32_t x, int32_t y, int32_t w, int32_t h,
                           const uint8_t *hist, uint32_t color) {
    fill_round_rect(x, y, w, h, 8, g_theme->sidebar_bg, 255);
    draw_round_rect_border(x, y, w, h, 8, g_theme->border, 180);

    for (int i = 1; i <= 3; i++) {
        fill_rect_alpha(x + 2, y + (h * i) / 4, w - 4, 1, g_theme->border, 120);
    }

    int32_t px_step = (w - 16) / (HIST_LEN - 1);
    if (px_step < 1) px_step = 1;
    int32_t ox = x + 8;
    int32_t base_y = y + h - 8;
    int32_t usable_h = h - 20;

    for (int i = 0; i < HIST_LEN; i++) {
        int32_t vh = (int32_t)((hist[i] * (uint32_t)usable_h) / 100u);
        if (vh < 2) vh = 2;
        int32_t sx = ox + i * px_step;
        int32_t sy = base_y - vh;
        fill_rect_alpha(sx, sy, px_step, vh, color, 48);
        if (i + 1 < HIST_LEN) {
            int32_t vh2 = (int32_t)((hist[i + 1] * (uint32_t)usable_h) / 100u);
            if (vh2 < 2) vh2 = 2;
            draw_thick_line(sx, sy, ox + (i + 1) * px_step, base_y - vh2, color);
        }
    }
}

void app_tasks_draw(const struct gui_win *w) {
    int32_t cx = w->x + 16;
    int32_t cy = w->y + TITLE_H + 12;
    int32_t cw = w->w - 32;

    struct task_info ti[MAX_TASKS];
    size_t n_tasks = sched_snapshot(ti, MAX_TASKS);

    int32_t kw = (cw - 24) / 4;
    char num1[16], num2[16], num3[16];
    uint_to_str((uint32_t)n_tasks, num1);
    uint_to_str(timer_seconds(), num2);
    str_cat(num2, "s", sizeof(num2));
    uint_to_str(pmm_total_frames() - pmm_used_frames(), num3);

    draw_metric_card(cx,                cy, kw, 56, "TASKS",   num1, NULL, g_theme->ok);
    draw_metric_card(cx + kw + 8,       cy, kw, 56, "UPTIME",  num2, NULL, g_theme->accent);
    draw_metric_card(cx + (kw + 8) * 2, cy, kw, 56, "FREE PG", num3, NULL, g_theme->accent_alt);
    draw_metric_card(cx + (kw + 8) * 3, cy, kw, 56, "MOUNTS",  "3 FS", NULL, g_theme->warn);

    int32_t gy = cy + 68;
    int32_t gw = (cw - 12) / 2;
    draw_text(cx + 4, gy, "CPU / PIT ACTIVITY", g_theme->text_muted, 1);
    draw_text(cx + gw + 16, gy, "MEMORY USAGE (%)", g_theme->text_muted, 1);
    draw_sparkline(cx, gy + 14, gw, 92, g_act_hist, g_theme->ok);
    draw_sparkline(cx + gw + 12, gy + 14, gw, 92, g_mem_hist, g_theme->accent);

    int32_t ty = gy + 118;
    int32_t th = (w->y + w->h - 14) - ty;
    if (th < 80) th = 80;
    fill_round_rect(cx, ty, cw, th, 8, g_theme->card_bg, 255);
    draw_round_rect_border(cx, ty, cw, th, 8, g_theme->border, 180);

    draw_text(cx + 14, ty + 10, "PID", g_theme->text_dim, 1);
    draw_text(cx + 68, ty + 10, "STATE", g_theme->text_dim, 1);
    draw_text(cx + 164, ty + 10, "TICKS", g_theme->text_dim, 1);
    draw_text(cx + 250, ty + 10, "NAME", g_theme->text_dim, 1);
    fill_rect(cx + 1, ty + 24, cw - 2, 1, g_theme->border);

    char num[16];
    for (size_t i = 0; i < n_tasks; i++) {
        int32_t ry = ty + 32 + (int32_t)i * 22;
        if (ry + 16 > ty + th - 4) break;
        if ((i & 1u) == 1u) fill_rect_alpha(cx + 4, ry - 3, cw - 8, 20, g_theme->sidebar_bg, 120);
        uint_to_str(ti[i].pid, num);
        draw_text(cx + 14, ry + 2, num, g_theme->text, 1);

        const char *st = (ti[i].state == TASK_RUNNING) ? "RUNNING" :
                         (ti[i].state == TASK_SLEEPING) ? "SLEEP" :
                         (ti[i].state == TASK_READY) ? "READY" : "ZOMBIE";
        uint32_t sc = (ti[i].state == TASK_RUNNING) ? g_theme->ok : g_theme->accent;
        draw_text(cx + 68, ry + 2, st, sc, 1);

        uint_to_str(ti[i].cpu_ticks, num);
        draw_text(cx + 164, ry + 2, num, g_theme->text_muted, 1);
        draw_text(cx + 250, ry + 2, ti[i].name, g_theme->text, 1);
    }
}
