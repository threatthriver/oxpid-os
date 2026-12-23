#include "gui_internal.h"

int g_wall_id = WALL_MIDNIGHT;

static const char *WALL_NAMES[WALL_COUNT] = {
    "Midnight", "Aurora", "Horizon", "Solar Dusk"
};

const char *gui_wallpaper_name(int id) {
    if (id < 0 || id >= WALL_COUNT) id = 0;
    return WALL_NAMES[id];
}

static uint32_t radial_falloff(int32_t x, int32_t y, int32_t cx, int32_t cy, int32_t radius) {
    int32_t dx = x - cx;
    int32_t dy = y - cy;
    uint32_t d2 = (uint32_t)(dx * dx + dy * dy);
    uint32_t r2 = (uint32_t)(radius * radius);
    if (d2 >= r2) return 0;
    uint32_t t = 255u - (d2 * 255u) / r2;
    return (t * t) / 255u;
}

void gui_build_wallpaper(int id) {
    uint32_t seed = 0x13572468u;
    for (int32_t y = 0; y < (int32_t)FB_HEIGHT; y++) {
        uint32_t *row = &g_wallpaper[y * (int32_t)FB_WIDTH];
        uint32_t ty = (uint32_t)((y * 255) / (int32_t)FB_HEIGHT);

        for (int32_t x = 0; x < (int32_t)FB_WIDTH; x++) {
            uint32_t tx = (uint32_t)((x * 255) / (int32_t)FB_WIDTH);
            uint32_t col;

            if (id == WALL_MIDNIGHT) {
                uint32_t base = lerp_rgb(0x060B18u, 0x0F1E3Du, ty);
                base = lerp_rgb(base, 0x131630u, tx / 3u);
                col = add_rgb_scaled(base, 0x0EA5E9u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 2, (int32_t)FB_HEIGHT / 2, 500) * 145u) / 255u);
                col = add_rgb_scaled(col,  0x6366F1u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 4, (int32_t)FB_HEIGHT / 3, 380) * 115u) / 255u);
                col = add_rgb_scaled(col,  0x22D3EEu, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 5) / 8, (int32_t)FB_HEIGHT / 2 + 20, 280) * 95u)  / 255u);
                col = add_rgb_scaled(col,  0xEC4899u, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 3) / 4, (int32_t)FB_HEIGHT / 4, 320) * 58u)  / 255u);

                int32_t dx = x - (int32_t)(FB_WIDTH / 2);
                int32_t dy = (y - ((int32_t)FB_HEIGHT * 56) / 100) * 2;
                int32_t ring = dx * dx + dy * dy;
                int32_t r_min = 240 * 240;
                int32_t r_max = 330 * 330;
                if (ring > r_min && ring < r_max) {
                    int32_t mid = (r_min + r_max) / 2;
                    int32_t half = (r_max - r_min) / 2;
                    int32_t diff = (ring > mid) ? (ring - mid) : (mid - ring);
                    if (diff < half) {
                        uint32_t glow = (uint32_t)(((half - diff) * 255) / half);
                        col = add_rgb_scaled(col, 0x38BDF8u, (glow * glow * 32u) / (255u * 255u));
                    }
                }
            } else if (id == WALL_AURORA) {
                uint32_t base = lerp_rgb(0x040B14u, 0x091A28u, ty);
                col = add_rgb_scaled(base, 0x10B981u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 3, (int32_t)FB_HEIGHT / 3, 460) * 135u) / 255u);
                col = add_rgb_scaled(col,  0x06B6D4u, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 2) / 3, ((int32_t)FB_HEIGHT * 2) / 5, 420) * 130u) / 255u);
                col = add_rgb_scaled(col,  0x8B5CF6u, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 4) / 5, (int32_t)FB_HEIGHT / 4, 380) * 105u) / 255u);
                col = add_rgb_scaled(col,  0x34D399u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 2, ((int32_t)FB_HEIGHT * 2) / 3, 320) * 85u)  / 255u);
                int32_t wave = (x / 2) + ((x * x) / 4200);
                int32_t dist = y - (180 + (wave % 260) - 100);
                if (dist < 0) dist = -dist;
                if (dist < 90) {
                    uint32_t band = (uint32_t)(((90 - dist) * (90 - dist)) / 36);
                    if (band > 255u) band = 255u;
                    col = add_rgb_scaled(col, 0x2DD4BFu, (band * 55u) / 255u);
                }
                if (y < ((int32_t)FB_HEIGHT * 3) / 5) {
                    seed = seed * 1664525u + 1013904223u;
                    if ((seed & 0x1FFFu) == 0u) {
                        col = add_rgb_scaled(col, 0xFFFFFFu, 140u + (seed >> 26));
                    }
                }
            } else if (id == WALL_HORIZON) {
                uint32_t base = lerp_rgb(0xDCEBFFu, 0x7FB4EEu, ty);
                base = lerp_rgb(base, 0xC9D8FAu, tx / 3u);
                col = add_rgb_scaled(base, 0xFFFFFFu, (radial_falloff(x, y, (int32_t)FB_WIDTH / 2, ((int32_t)FB_HEIGHT * 4) / 9, 460) * 90u) / 255u);
                col = add_rgb_scaled(col,  0x38BDF8u, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 2) / 5, ((int32_t)FB_HEIGHT * 5) / 9, 360) * 75u) / 255u);
                col = add_rgb_scaled(col,  0xA78BFAu, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 2) / 3, ((int32_t)FB_HEIGHT * 3) / 8, 320) * 65u) / 255u);
                col = add_rgb_scaled(col,  0xFBCFE8u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 5, (int32_t)FB_HEIGHT / 4, 340) * 48u) / 255u);
            } else {
                /* Solar Dusk: warm plum/indigo twilight + golden sun halo */
                uint32_t base = lerp_rgb(0x160B24u, 0x2E1438u, ty);
                base = lerp_rgb(base, 0x1A0F2Cu, tx / 2u);
                col = add_rgb_scaled(base, 0xF97316u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 2, ((int32_t)FB_HEIGHT * 3) / 5, 460) * 155u) / 255u);
                col = add_rgb_scaled(col,  0xEC4899u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 3, ((int32_t)FB_HEIGHT * 4) / 9, 400) * 120u) / 255u);
                col = add_rgb_scaled(col,  0xFBBF24u, (radial_falloff(x, y, (int32_t)FB_WIDTH / 2, ((int32_t)FB_HEIGHT * 6) / 10, 210) * 120u) / 255u);
                col = add_rgb_scaled(col,  0x8B5CF6u, (radial_falloff(x, y, ((int32_t)FB_WIDTH * 3) / 4, ((int32_t)FB_HEIGHT * 2) / 7, 360) * 85u)  / 255u);
                /* Layered horizon mountain silhouettes */
                int32_t h1 = ((int32_t)FB_HEIGHT * 73) / 100 + ((x * 7) % 120 > 60 ? 60 - ((x * 7) % 60) : ((x * 7) % 60)) / 3;
                if (y > h1) col = lerp_rgb(col, 0x0F081Au, 180u);
            }

            /* Subtle +/-1 anti-banding dither */
            seed = seed * 1664525u + 1013904223u;
            int32_t d = (int32_t)((seed >> 28) & 3u) - 1;
            int32_t r = (int32_t)((col >> 16) & 0xFFu) + d;
            int32_t g = (int32_t)((col >> 8)  & 0xFFu) + d;
            int32_t b = (int32_t)( col        & 0xFFu) + d;
            if (r < 0) r = 0;
            if (g < 0) g = 0;
            if (b < 0) b = 0;
            row[x] = make_rgb((uint32_t)r, (uint32_t)g, (uint32_t)b);
        }
    }
}

void gui_set_wallpaper(int id) {
    g_wall_id = id % WALL_COUNT;
    if (g_wall_id == WALL_HORIZON) {
        gui_set_theme(THEME_LIGHT_BLM);
    } else if (g_wall_id == WALL_SOLAR) {
        gui_set_theme(THEME_SOLAR_DUSK);
    } else if (g_wall_id == WALL_AURORA) {
        gui_set_theme(THEME_NORD_FROST);
    } else {
        gui_set_theme(THEME_DARK_MICA);
    }
    gui_build_wallpaper(g_wall_id);
}
