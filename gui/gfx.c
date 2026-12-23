#include "gui_internal.h"

void memcpy32(uint32_t *dst, const uint32_t *src, uint32_t count) {
    __asm__ volatile (
        "rep movsl"
        : "+D"(dst), "+S"(src), "+c"(count)
        :
        : "memory"
    );
}

void memset32(uint32_t *dst, uint32_t value, uint32_t count) {
    __asm__ volatile (
        "rep stosl"
        : "+D"(dst), "+c"(count)
        : "a"(value)
        : "memory"
    );
}

void restore_rect_to_fb(uint32_t *fb, int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!fb || w <= 0 || h <= 0) return;
    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = (x + w > (int32_t)FB_WIDTH) ? (int32_t)FB_WIDTH : (x + w);
    int32_t y1 = (y + h > (int32_t)FB_HEIGHT) ? (int32_t)FB_HEIGHT : (y + h);
    if (x0 >= x1 || y0 >= y1) return;
    uint32_t span = (uint32_t)(x1 - x0);
    for (int32_t py = y0; py < y1; py++) {
        uint32_t off = (uint32_t)(py * (int32_t)FB_WIDTH + x0);
        memcpy32(fb + off, g_backbuf + off, span);
    }
}

void put_px(int32_t x, int32_t y, uint32_t color) {
    if (x >= 0 && y >= 0 && x < (int32_t)FB_WIDTH && y < (int32_t)FB_HEIGHT) {
        g_backbuf[y * (int32_t)FB_WIDTH + x] = color;
    }
}

void put_px_alpha(int32_t x, int32_t y, uint32_t color, uint8_t alpha) {
    if (alpha == 0u) return;
    if (x >= 0 && y >= 0 && x < (int32_t)FB_WIDTH && y < (int32_t)FB_HEIGHT) {
        int32_t idx = y * (int32_t)FB_WIDTH + x;
        g_backbuf[idx] = blend_pixel(g_backbuf[idx], color, alpha);
    }
}

void fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color) {
    if (w <= 0 || h <= 0) return;
    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = (x + w > (int32_t)FB_WIDTH) ? (int32_t)FB_WIDTH : (x + w);
    int32_t y1 = (y + h > (int32_t)FB_HEIGHT) ? (int32_t)FB_HEIGHT : (y + h);
    if (x0 >= x1 || y0 >= y1) return;
    uint32_t span = (uint32_t)(x1 - x0);
    for (int32_t py = y0; py < y1; py++) {
        memset32(&g_backbuf[py * (int32_t)FB_WIDTH + x0], color, span);
    }
}

void fill_rect_alpha(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, uint8_t alpha) {
    if (w <= 0 || h <= 0 || alpha == 0u) return;
    if (alpha == 255u) {
        fill_rect(x, y, w, h, color);
        return;
    }
    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = (x + w > (int32_t)FB_WIDTH) ? (int32_t)FB_WIDTH : (x + w);
    int32_t y1 = (y + h > (int32_t)FB_HEIGHT) ? (int32_t)FB_HEIGHT : (y + h);
    if (x0 >= x1 || y0 >= y1) return;

    uint32_t a = alpha;
    uint32_t inv = 255u - a;
    uint32_t sr = ((color >> 16) & 0xFFu) * a + 128u;
    uint32_t sg = ((color >> 8)  & 0xFFu) * a + 128u;
    uint32_t sb = ( color        & 0xFFu) * a + 128u;

    for (int32_t py = y0; py < y1; py++) {
        uint32_t *row = &g_backbuf[py * (int32_t)FB_WIDTH];
        for (int32_t px = x0; px < x1; px++) {
            uint32_t dst = row[px];
            uint32_t r = sr + ((dst >> 16) & 0xFFu) * inv;
            uint32_t g = sg + ((dst >> 8)  & 0xFFu) * inv;
            uint32_t b = sb + ( dst        & 0xFFu) * inv;
            r = (r + (r >> 8)) >> 8;
            g = (g + (g >> 8)) >> 8;
            b = (b + (b >> 8)) >> 8;
            row[px] = (r << 16) | (g << 8) | b;
        }
    }
}

void fill_rect_vgrad(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c0, uint32_t c1) {
    if (w <= 0 || h <= 0) return;
    int32_t denom = (h > 1) ? (h - 1) : 1;
    for (int32_t py = 0; py < h; py++) {
        uint32_t col = lerp_rgb(c0, c1, (uint32_t)((py * 255) / denom));
        fill_rect(x, y + py, w, 1, col);
    }
}

void draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color) {
    int32_t dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int32_t dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx - dy;
    for (;;) {
        put_px(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void draw_thick_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color) {
    draw_line(x0, y0, x1, y1, color);
    draw_line(x0 + 1, y0, x1 + 1, y1, color);
    draw_line(x0, y0 + 1, x1, y1 + 1, color);
}

static uint32_t corner_coverage(int32_t dx, int32_t dy, int32_t r) {
    int32_t r2_4 = (r * 4) * (r * 4);
    int32_t hits = 0;
    for (int32_t sy = 0; sy < 4; sy++) {
        int32_t oy = dy * 4 + sy + 1;
        for (int32_t sx = 0; sx < 4; sx++) {
            int32_t ox = dx * 4 + sx + 1;
            if (ox * ox + oy * oy <= r2_4) hits++;
        }
    }
    return (uint32_t)hits;
}

static void fill_round_rect_ex(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r,
                               uint32_t color, uint8_t alpha, bool round_top, bool round_bot) {
    if (w <= 0 || h <= 0 || alpha == 0u) return;
    int32_t max_r = (w < h ? w : h) / 2;
    if (r > max_r) r = max_r;
    if (r <= 0 || (!round_top && !round_bot)) {
        fill_rect_alpha(x, y, w, h, color, alpha);
        return;
    }

    int32_t rt = round_top ? r : 0;
    int32_t rb = round_bot ? r : 0;

    fill_rect_alpha(x, y + rt, w, h - rt - rb, color, alpha);

    if (rt > 0) {
        fill_rect_alpha(x + rt, y, w - 2 * rt, rt, color, alpha);
        for (int32_t py = 0; py < rt; py++) {
            int32_t dy = rt - 1 - py;
            for (int32_t px = 0; px < rt; px++) {
                int32_t dx = rt - 1 - px;
                uint32_t cov = corner_coverage(dx, dy, rt);
                if (cov > 0) {
                    uint8_t a = (uint8_t)(((uint32_t)alpha * cov) / 16u);
                    put_px_alpha(x + px, y + py, color, a);
                    put_px_alpha(x + w - 1 - px, y + py, color, a);
                }
            }
        }
    }

    if (rb > 0) {
        fill_rect_alpha(x + rb, y + h - rb, w - 2 * rb, rb, color, alpha);
        for (int32_t py = 0; py < rb; py++) {
            int32_t dy = py;
            for (int32_t px = 0; px < rb; px++) {
                int32_t dx = rb - 1 - px;
                uint32_t cov = corner_coverage(dx, dy, rb);
                if (cov > 0) {
                    uint8_t a = (uint8_t)(((uint32_t)alpha * cov) / 16u);
                    put_px_alpha(x + px, y + h - rb + py, color, a);
                    put_px_alpha(x + w - 1 - px, y + h - rb + py, color, a);
                }
            }
        }
    }
}

void fill_round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha) {
    fill_round_rect_ex(x, y, w, h, r, color, alpha, true, true);
}

void fill_round_rect_top(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha) {
    fill_round_rect_ex(x, y, w, h, r, color, alpha, true, false);
}

void draw_round_rect_border(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha) {
    if (w < 2 || h < 2 || alpha == 0u) return;
    int32_t max_r = (w < h ? w : h) / 2;
    if (r > max_r) r = max_r;
    if (r <= 0) {
        fill_rect_alpha(x, y, w, 1, color, alpha);
        fill_rect_alpha(x, y + h - 1, w, 1, color, alpha);
        fill_rect_alpha(x, y + 1, 1, h - 2, color, alpha);
        fill_rect_alpha(x + w - 1, y + 1, 1, h - 2, color, alpha);
        return;
    }

    fill_rect_alpha(x + r, y, w - 2 * r, 1, color, alpha);
    fill_rect_alpha(x + r, y + h - 1, w - 2 * r, 1, color, alpha);
    fill_rect_alpha(x, y + r, 1, h - 2 * r, color, alpha);
    fill_rect_alpha(x + w - 1, y + r, 1, h - 2 * r, color, alpha);

    int32_t ro2 = r * r;
    int32_t ri2 = (r - 1) * (r - 1);
    for (int32_t dy = 0; dy < r; dy++) {
        for (int32_t dx = 0; dx < r; dx++) {
            int32_t ox = dx + 1;
            int32_t oy = dy + 1;
            int32_t d2 = ox * ox + oy * oy;
            if (d2 <= ro2 + r && d2 >= ri2 - r / 2) {
                int32_t rx = r - 1 - dx;
                int32_t ry = r - 1 - dy;
                uint8_t a = (d2 > ro2) ? (uint8_t)(alpha / 3u) : alpha;
                put_px_alpha(x + rx,         y + ry,         color, a);
                put_px_alpha(x + w - 1 - rx, y + ry,         color, a);
                put_px_alpha(x + rx,         y + h - 1 - ry, color, a);
                put_px_alpha(x + w - 1 - rx, y + h - 1 - ry, color, a);
            }
        }
    }
}

void fill_circle_aa(int32_t cx, int32_t cy, int32_t r, uint32_t color, uint8_t alpha) {
    if (r <= 0 || alpha == 0u) return;
    int32_t r2 = r * r;
    int32_t edge = (r + 1) * (r + 1);
    for (int32_t dy = -r; dy <= r; dy++) {
        for (int32_t dx = -r; dx <= r; dx++) {
            int32_t d2 = dx * dx + dy * dy;
            if (d2 <= r2) {
                put_px_alpha(cx + dx, cy + dy, color, alpha);
            } else if (d2 < edge) {
                uint8_t a = (uint8_t)(((uint32_t)alpha * (uint32_t)(edge - d2)) / (uint32_t)(edge - r2));
                put_px_alpha(cx + dx, cy + dy, color, a);
            }
        }
    }
}

void draw_circle_outline(int32_t cx, int32_t cy, int32_t r, uint32_t color, uint8_t alpha) {
    int32_t ro2 = r * r;
    int32_t ri2 = (r - 2) * (r - 2);
    for (int32_t dy = -r; dy <= r; dy++) {
        for (int32_t dx = -r; dx <= r; dx++) {
            int32_t d2 = dx * dx + dy * dy;
            if (d2 <= ro2 && d2 >= ri2) {
                put_px_alpha(cx + dx, cy + dy, color, alpha);
            }
        }
    }
}

/* Pure-integer clockwise circular progress ring (angle estimated via quadrant + ratio) */
static uint32_t approx_angle_100(int32_t dx, int32_t dy) {
    /* Map (dx, dy) from 12 o'clock clockwise onto 0..99 */
    int32_t adx = (dx < 0) ? -dx : dx;
    int32_t ady = (dy < 0) ? -dy : dy;
    int32_t sum = adx + ady;
    if (sum == 0) return 0;
    /* Octant fraction in 0..25 */
    if (dx >= 0 && dy < 0)  return (uint32_t)((adx * 25) / sum);
    if (dx >= 0 && dy >= 0) return (uint32_t)(25 + (ady * 25) / sum);
    if (dx < 0  && dy >= 0) return (uint32_t)(50 + (adx * 25) / sum);
    return (uint32_t)(75 + (ady * 25) / sum);
}

void draw_ring_gauge(int32_t cx, int32_t cy, int32_t r_out, int32_t r_in,
                     uint32_t pct, uint32_t fg, uint32_t bg) {
    if (pct > 100u) pct = 100u;
    int32_t ro2 = r_out * r_out;
    int32_t ri2 = r_in * r_in;
    for (int32_t dy = -r_out; dy <= r_out; dy++) {
        for (int32_t dx = -r_out; dx <= r_out; dx++) {
            int32_t d2 = dx * dx + dy * dy;
            if (d2 >= ri2 && d2 <= ro2) {
                uint32_t ang = approx_angle_100(dx, dy);
                put_px(cx + dx, cy + dy, (ang < pct) ? fg : bg);
            }
        }
    }
}

void draw_soft_shadow(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, bool strong) {
    uint32_t sc = g_theme->shadow;
    if (strong) {
        fill_round_rect(x - 4, y + 6, w + 8, h + 10, r + 6, sc, 18);
        fill_round_rect(x - 2, y + 5, w + 4, h + 6,  r + 4, sc, 28);
        fill_round_rect(x,     y + 3, w,     h + 2,  r + 1, sc, 42);
    } else {
        fill_round_rect(x - 2, y + 4, w + 4, h + 6,  r + 4, sc, 16);
        fill_round_rect(x,     y + 2, w,     h + 2,  r + 1, sc, 28);
    }
}

void draw_metric_card(int32_t x, int32_t y, int32_t w, int32_t h,
                      const char *label, const char *val, const char *sub, uint32_t accent) {
    fill_round_rect(x, y, w, h, 8, g_theme->card_bg, 255);
    draw_round_rect_border(x, y, w, h, 8, g_theme->border, 200);
    fill_round_rect(x + 12, y + 12, 3, 12, 1, accent, 255);
    draw_text(x + 20, y + 13, label, g_theme->text_muted, 1);
    draw_text_trunc(x + 12, y + 32, (w - 20) / 8, val, g_theme->text);
    if (sub) {
        draw_text_trunc(x + 12, y + 49, (w - 20) / 8, sub, g_theme->text_dim);
    }
}
