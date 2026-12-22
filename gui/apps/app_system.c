#include "../gui_internal.h"
#include <oxpid/cpuid.h>
#include <oxpid/mm.h>
#include <oxpid/timer.h>
#include <oxpid/string.h>

static struct cpu_info g_cpu;
static bool g_cpu_ready = false;

void app_system_init(void) {
    if (!g_cpu_ready) {
        cpuid_detect(&g_cpu);
        g_cpu_ready = true;
    }
}

void app_system_draw(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 16;
    int32_t cy = w->y + TITLE_H + 12;
    int32_t cw = w->w - 32;

    /* Hero banner */
    fill_round_rect(cx, cy, cw, 72, 10, g_theme->card_bg, 255);
    draw_round_rect_border(cx, cy, cw, 72, 10, g_theme->border, 200);
    fill_round_rect(cx + 12, cy + 14, 44, 44, 10, g_theme->accent_soft, 255);
    draw_oxpid_logo(cx + 20, cy + 22, 13, g_theme->accent, g_theme->accent_alt);
    draw_text(cx + 68, cy + 17, "OXPID OS 1.8", g_theme->text, 2);
    draw_text(cx + 68, cy + 43, "i686 | Ring 3 | ELF32", g_theme->text_muted, 1);

    char up_s[24], num[16];
    uint_to_str(timer_seconds(), num);
    str_cpy(up_s, "UP ");
    str_cat(up_s, num, sizeof(up_s));
    str_cat(up_s, "s", sizeof(up_s));
    int32_t pw = text_width(up_s, 1) + 26;
    int32_t px = cx + cw - pw - 12;
    fill_round_rect(px, cy + 15, pw, 22, 11, g_theme->accent_soft, 255);
    draw_round_rect_border(px, cy + 15, pw, 22, 11, g_theme->ok, 100);
    fill_circle_aa(px + 10, cy + 26, 3, g_theme->ok, 255);
    draw_text(px + 18, cy + 22, up_s, g_theme->ok, 1);

    /* Processor card */
    int32_t y2 = cy + 84;
    draw_metric_card(cx, y2, cw, 64, "PROCESSOR", g_cpu.brand, g_cpu.vendor, g_theme->accent);

    /* RAM Ring Gauge + Heap card */
    int32_t y3 = y2 + 76;
    uint32_t tf = pmm_total_frames();
    uint32_t uf = pmm_used_frames();
    uint32_t pct = (tf > 0) ? (uf * 100u) / tf : 0;
    int32_t half_w = (cw - 12) / 2;

    fill_round_rect(cx, y3, half_w, 92, 8, g_theme->card_bg, 255);
    draw_round_rect_border(cx, y3, half_w, 92, 8, g_theme->border, 200);
    draw_text(cx + 12, y3 + 11, "PHYSICAL RAM", g_theme->text_muted, 1);
    draw_ring_gauge(cx + 42, y3 + 56, 26, 18, pct, g_theme->accent, g_theme->border);
    uint_to_str(pct, num);
    str_cpy(up_s, num);
    str_cat(up_s, "%", sizeof(up_s));
    draw_text_centered(cx + 42, y3 + 52, up_s, g_theme->text, 1);
    uint_to_str(pmm_total_kb() / 1024u, num);
    str_cpy(up_s, num);
    str_cat(up_s, " MiB", sizeof(up_s));
    draw_text(cx + 78, y3 + 42, up_s, g_theme->text, 1);
    draw_text(cx + 78, y3 + 58, "Paging ON", g_theme->ok, 1);

    uint32_t ht = (uint32_t)(heap_total_bytes() / 1024u);
    uint32_t hu = (uint32_t)(heap_used_bytes() / 1024u);
    int32_t hx = cx + half_w + 12;
    fill_round_rect(hx, y3, half_w, 92, 8, g_theme->card_bg, 255);
    draw_round_rect_border(hx, y3, half_w, 92, 8, g_theme->border, 200);
    draw_text(hx + 12, y3 + 11, "KERNEL HEAP", g_theme->text_muted, 1);
    uint_to_str(ht, num);
    str_cpy(up_s, num);
    str_cat(up_s, " KiB", sizeof(up_s));
    draw_text(hx + 12, y3 + 32, up_s, g_theme->text, 1);
    fill_round_rect(hx + 12, y3 + 52, half_w - 24, 10, 5, g_theme->border, 160);
    int32_t fwh = (ht > 0) ? (int32_t)((hu * (uint32_t)(half_w - 24)) / ht) : 0;
    if (fwh < 10) fwh = 10;
    fill_round_rect(hx + 12, y3 + 52, fwh, 10, 5, g_theme->ok, 255);
    draw_text(hx + 12, y3 + 70, "@ 0x00800000", g_theme->text_dim, 1);

    /* Feature chips */
    int32_t y4 = y3 + 104;
    static const char *chips[4] = { "int 0x80", "Ring 3", "ELF32", "OXPIDFS" };
    int32_t chip_w = (cw - 24) / 4;
    for (int i = 0; i < 4; i++) {
        int32_t bx = cx + i * (chip_w + 8);
        fill_round_rect(bx, y4, chip_w, 24, 6, g_theme->accent_soft, 210);
        draw_text_centered(bx + chip_w / 2, y4 + 8, chips[i], g_theme->accent, 1);
    }

    /* Quick launch strip */
    int32_t y5 = y4 + 34;
    int32_t act_w = (cw - 16) / 3;
    const char *acts[3] = { "Open Term", "Settings", g_theme->dark ? "Light UI" : "Dark UI" };
    for (int i = 0; i < 3; i++) {
        int32_t bx = cx + i * (act_w + 8);
        bool hov = (mx >= bx && mx <= bx + act_w && my >= y5 && my <= y5 + 28);
        fill_round_rect(bx, y5, act_w, 28, 7, hov ? g_theme->card_hover : g_theme->card_bg, 255);
        draw_round_rect_border(bx, y5, act_w, 28, 7, hov ? g_theme->accent : g_theme->border, 220);
        draw_text_centered(bx + act_w / 2, y5 + 10, acts[i], g_theme->text, 1);
    }
}

void app_system_click(const struct gui_win *w, int32_t mx, int32_t my) {
    int32_t cx = w->x + 16;
    int32_t cw = w->w - 32;
    int32_t y5 = w->y + TITLE_H + 12 + 84 + 76 + 104 + 34;
    int32_t act_w = (cw - 16) / 3;
    if (my >= y5 && my <= y5 + 28) {
        if (mx >= cx && mx <= cx + act_w) gui_open_app(APP_TERM);
        else if (mx >= cx + act_w + 8 && mx <= cx + 2 * act_w + 8) gui_open_app(APP_SETTINGS);
        else if (mx >= cx + 2 * (act_w + 8) && mx <= cx + cw) gui_toggle_theme();
    }
}
