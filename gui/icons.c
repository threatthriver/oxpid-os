#include "gui_internal.h"

static const char *CURSOR_BMP[18] = {
    "X...........",
    "XX..........",
    "XOX.........",
    "XOOX........",
    "XOOOX.......",
    "XOOOOX......",
    "XOOOOOX.....",
    "XOOOOOOX....",
    "XOOOOOOOX...",
    "XOOOOOOOOX..",
    "XOOOOOOOOOX.",
    "XOOOOXXXXXX.",
    "XOOXOX......",
    "XOX.XOX.....",
    "XX..XOX.....",
    "X....XOX....",
    ".....XOX....",
    "......XX...."
};

void draw_oxpid_logo(int32_t x, int32_t y, int32_t sz, uint32_t c1, uint32_t c2) {
    int32_t g = 2;
    fill_round_rect(x,          y,          sz, sz, 2, c1, 255);
    fill_round_rect(x + sz + g, y,          sz, sz, 2, c2, 255);
    fill_round_rect(x,          y + sz + g, sz, sz, 2, c2, 255);
    fill_round_rect(x + sz + g, y + sz + g, sz, sz, 2, c1, 255);
}

void draw_app_icon(int id, int32_t x, int32_t y, int32_t sz) {
    int32_t r = sz / 4;
    if (r < 4) r = 4;

    if (id == APP_SYS) {
        fill_round_rect(x, y, sz, sz, r, 0x0369A1u, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0x0EA5E9u, 110);
        draw_round_rect_border(x, y, sz, sz, r, 0x7DD3FCu, 140);
        int32_t p = sz / 4;
        int32_t cw = sz - p * 2;
        fill_round_rect(x + p, y + p, cw, cw, 2, 0xE0F2FEu, 255);
        fill_rect(x + p + 3, y + p + 3, cw - 6, cw - 6, 0x0284C7u);
        int32_t m = sz / 2;
        fill_rect(x + m - 4, y + p - 3, 2, 3, 0xBAE6FDu);
        fill_rect(x + m + 2, y + p - 3, 2, 3, 0xBAE6FDu);
        fill_rect(x + m - 4, y + p + cw, 2, 3, 0xBAE6FDu);
        fill_rect(x + m + 2, y + p + cw, 2, 3, 0xBAE6FDu);
        fill_rect(x + p - 3, y + m - 4, 3, 2, 0xBAE6FDu);
        fill_rect(x + p - 3, y + m + 2, 3, 2, 0xBAE6FDu);
        fill_rect(x + p + cw, y + m - 4, 3, 2, 0xBAE6FDu);
        fill_rect(x + p + cw, y + m + 2, 3, 2, 0xBAE6FDu);
    } else if (id == APP_FILES) {
        fill_round_rect(x, y, sz, sz, r, 0xB45309u, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0xF59E0Bu, 130);
        draw_round_rect_border(x, y, sz, sz, r, 0xFDE68Au, 130);
        int32_t fx = x + sz / 5;
        int32_t fy = y + sz / 3;
        int32_t fw = sz - (sz * 2) / 5;
        int32_t fh = sz / 2 - 1;
        fill_round_rect(fx, fy - 4, fw / 2, 6, 2, 0xFCD34Du, 255);
        fill_round_rect(fx, fy - 1, fw, fh + 2, 3, 0xFEF3C7u, 255);
        fill_rect(fx + 2, fy + 2, fw - 4, fh - 4, 0xFBBF24u);
    } else if (id == APP_TASKS) {
        fill_round_rect(x, y, sz, sz, r, 0x047857u, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0x10B981u, 110);
        draw_round_rect_border(x, y, sz, sz, r, 0x6EE7B7u, 130);
        int32_t my = y + sz / 2 + 1;
        int32_t x0 = x + sz / 5;
        int32_t x1 = x + sz / 3 + 1;
        int32_t x2 = x + sz / 2 - 2;
        int32_t x3 = x + sz / 2 + 3;
        int32_t x4 = x + (sz * 2) / 3;
        int32_t x5 = x + sz - sz / 5;
        draw_line(x0, my, x1, my, 0xECFDF5u);
        draw_line(x1, my, x2, my - sz / 4, 0xECFDF5u);
        draw_line(x2, my - sz / 4, x3, my + sz / 5, 0xECFDF5u);
        draw_line(x3, my + sz / 5, x4, my - 2, 0xECFDF5u);
        draw_line(x4, my - 2, x5, my, 0xECFDF5u);
    } else if (id == APP_TERM) {
        fill_round_rect(x, y, sz, sz, r, 0x0F172Au, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0x334155u, 85);
        draw_round_rect_border(x, y, sz, sz, r, 0x64748Bu, 160);
        int32_t tx = x + sz / 4;
        int32_t ty = y + sz / 3;
        draw_line(tx, ty, tx + sz / 8 + 1, ty + sz / 8, 0x4ADE80u);
        draw_line(tx + sz / 8 + 1, ty + sz / 8, tx, ty + sz / 4, 0x4ADE80u);
        fill_rect(tx + sz / 4, ty + sz / 4 - 1, sz / 4, 2, 0x38BDF8u);
    } else if (id == APP_LOGS) {
        fill_round_rect(x, y, sz, sz, r, 0x4338CAu, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0x6366F1u, 110);
        draw_round_rect_border(x, y, sz, sz, r, 0xA5B4FCu, 140);
        int32_t lx = x + sz / 4;
        int32_t ly = y + sz / 4 + 1;
        int32_t lw = sz / 2;
        fill_rect(lx, ly, lw, 2, 0xE0E7FFu);
        fill_rect(lx, ly + sz / 7, lw - 2, 2, 0x6EE7B7u);
        fill_rect(lx, ly + (sz * 2) / 7, lw, 2, 0xE0E7FFu);
        fill_rect(lx, ly + (sz * 3) / 7, lw - 4, 2, 0xA5B4FCu);
    } else if (id == APP_CALC) {
        fill_round_rect(x, y, sz, sz, r, 0x9A3412u, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0xEA580Cu, 115);
        draw_round_rect_border(x, y, sz, sz, r, 0xFDBA74u, 140);
        int32_t p = sz / 5;
        fill_round_rect(x + p, y + p, sz - 2 * p, sz / 5 + 1, 2, 0xFFF7EDu, 255);
        int32_t g = sz / 5;
        int32_t bs = (sz - 2 * p - 2) / 2;
        fill_rect(x + p, y + p + g + 2, bs, bs / 2 + 1, 0xFED7AAu);
        fill_rect(x + p + bs + 2, y + p + g + 2, bs, bs / 2 + 1, 0xFB923Cu);
        fill_rect(x + p, y + p + g + bs / 2 + 5, bs, bs / 2 + 1, 0xFED7AAu);
        fill_rect(x + p + bs + 2, y + p + g + bs / 2 + 5, bs, bs / 2 + 1, 0xFFFFFFu);
    } else if (id == APP_NOTES) {
        fill_round_rect(x, y, sz, sz, r, 0x0E7490u, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0x06B6D4u, 110);
        draw_round_rect_border(x, y, sz, sz, r, 0x67E8F9u, 140);
        int32_t p = sz / 4;
        fill_round_rect(x + p, y + p - 1, sz - 2 * p, sz - 2 * p + 2, 2, 0xECFEFFu, 255);
        fill_rect(x + p + 2, y + p + 3, sz - 2 * p - 4, 2, 0x0891B2u);
        fill_rect(x + p + 2, y + p + 7, sz - 2 * p - 6, 1, 0x67E8F9u);
        fill_rect(x + p + 2, y + p + 10, sz - 2 * p - 4, 1, 0x67E8F9u);
    } else if (id == APP_CLOCK) {
        fill_round_rect(x, y, sz, sz, r, 0x9D174Du, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0xEC4899u, 115);
        draw_round_rect_border(x, y, sz, sz, r, 0xF9A8D4u, 140);
        int32_t cx = x + sz / 2;
        int32_t cy = y + sz / 2;
        int32_t cr = sz / 3;
        fill_circle_aa(cx, cy, cr, 0xFDF2F8u, 255);
        draw_line(cx, cy, cx, cy - cr + 3, 0x831843u);
        draw_line(cx, cy, cx + cr - 4, cy + 2, 0xDB2777u);
    } else if (id == APP_SETTINGS) {
        fill_round_rect(x, y, sz, sz, r, 0x334155u, 255);
        fill_round_rect_top(x, y, sz, sz / 2, r, 0x64748Bu, 110);
        draw_round_rect_border(x, y, sz, sz, r, 0xCBD5E1u, 140);
        int32_t cx = x + sz / 2;
        int32_t cy = y + sz / 2;
        int32_t gr = sz / 4 + 1;
        fill_rect(cx - 2, cy - gr - 2, 4, (gr + 2) * 2, 0xE2E8F0u);
        fill_rect(cx - gr - 2, cy - 2, (gr + 2) * 2, 4, 0xE2E8F0u);
        fill_circle_aa(cx, cy, gr, 0xF8FAFCu, 255);
        fill_circle_aa(cx, cy, gr / 2, 0x475569u, 255);
    }
}

void draw_theme_icon(int32_t cx, int32_t cy, bool dark, uint32_t color) {
    if (dark) {
        fill_circle_aa(cx, cy, 6, color, 255);
        fill_circle_aa(cx + 3, cy - 2, 5, g_theme->dock_bg, 255);
    } else {
        fill_circle_aa(cx, cy, 4, color, 255);
        fill_rect(cx - 1, cy - 8, 2, 3, color);
        fill_rect(cx - 1, cy + 6, 2, 3, color);
        fill_rect(cx - 8, cy - 1, 3, 2, color);
        fill_rect(cx + 6, cy - 1, 3, 2, color);
        put_px(cx - 5, cy - 5, color);
        put_px(cx + 5, cy - 5, color);
        put_px(cx - 5, cy + 5, color);
        put_px(cx + 5, cy + 5, color);
    }
}

void draw_cursor_to_fb(uint32_t *fb, int32_t mx, int32_t my) {
    if (!fb) return;
    int32_t fw = (int32_t)FB_WIDTH;
    int32_t fh = (int32_t)FB_HEIGHT;
    for (int row = 0; row < 18; row++) {
        int32_t sy = my + row + 2;
        if (sy < 0 || sy >= fh) continue;
        for (int col = 0; col < 12; col++) {
            if (CURSOR_BMP[row][col] != '.') {
                int32_t sx = mx + col + 1;
                if (sx >= 0 && sx < fw) {
                    int32_t idx = sy * fw + sx;
                    fb[idx] = blend_pixel(g_backbuf[idx], 0x020617u, 90);
                }
            }
        }
    }
    for (int row = 0; row < 18; row++) {
        int32_t py = my + row;
        if (py < 0 || py >= fh) continue;
        for (int col = 0; col < 12; col++) {
            char ch = CURSOR_BMP[row][col];
            int32_t px = mx + col;
            if (px >= 0 && px < fw) {
                if (ch == 'X') fb[py * fw + px] = 0x020617u;
                else if (ch == 'O') fb[py * fw + px] = 0xFFFFFFu;
            }
        }
    }
}
