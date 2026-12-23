#include "gui_internal.h"

static const struct ui_theme THEMES[THEME_COUNT] = {
    /* 0: Dark Mica */
    {
        .name           = "Dark Mica",
        .dark           = true,
        .accent         = 0x38BDF8u,
        .accent_alt     = 0x6366F1u,
        .accent_soft    = 0x1E3A5Fu,
        .win_bg         = 0x111827u,
        .win_alpha      = 240,
        .title_active   = 0x1E293Bu,
        .title_inactive = 0x141C2Bu,
        .card_bg        = 0x1B2538u,
        .card_hover     = 0x26344Du,
        .sidebar_bg     = 0x0D1422u,
        .border         = 0x2C3A52u,
        .border_focus   = 0x38BDF8u,
        .highlight      = 0x64748Bu,
        .text           = 0xF1F5F9u,
        .text_muted     = 0x94A3B8u,
        .text_dim       = 0x64748Bu,
        .dock_bg        = 0x0F172Au,
        .dock_alpha     = 212,
        .menu_bg        = 0x111827u,
        .menu_alpha     = 242,
        .shadow         = 0x020617u,
        .ok             = 0x34D399u,
        .warn           = 0xFBBF24u,
        .danger         = 0xEF4444u
    },
    /* 1: Light Bloom */
    {
        .name           = "Light Bloom",
        .dark           = false,
        .accent         = 0x0284C7u,
        .accent_alt     = 0x6366F1u,
        .accent_soft    = 0xDBEAFEu,
        .win_bg         = 0xF8FAFCu,
        .win_alpha      = 244,
        .title_active   = 0xFFFFFFu,
        .title_inactive = 0xEEF2F6u,
        .card_bg        = 0xFFFFFFu,
        .card_hover     = 0xE2E8F0u,
        .sidebar_bg     = 0xEEF2F6u,
        .border         = 0xCBD5E1u,
        .border_focus   = 0x0284C7u,
        .highlight      = 0xFFFFFFu,
        .text           = 0x0F172Au,
        .text_muted     = 0x475569u,
        .text_dim       = 0x94A3B8u,
        .dock_bg        = 0xF8FAFCu,
        .dock_alpha     = 216,
        .menu_bg        = 0xFFFFFFu,
        .menu_alpha     = 244,
        .shadow         = 0x0F172Au,
        .ok             = 0x059669u,
        .warn           = 0xD97706u,
        .danger         = 0xDC2626u
    },
    /* 2: Nord Frost */
    {
        .name           = "Nord Frost",
        .dark           = true,
        .accent         = 0x88C0D0u,
        .accent_alt     = 0x81A1C1u,
        .accent_soft    = 0x3B4252u,
        .win_bg         = 0x2E3440u,
        .win_alpha      = 242,
        .title_active   = 0x3B4252u,
        .title_inactive = 0x2B303Bu,
        .card_bg        = 0x3B4252u,
        .card_hover     = 0x434C5Eu,
        .sidebar_bg     = 0x242933u,
        .border         = 0x4C566Au,
        .border_focus   = 0x88C0D0u,
        .highlight      = 0x81A1C1u,
        .text           = 0xECEFF4u,
        .text_muted     = 0xD8DEE9u,
        .text_dim       = 0x7B88A1u,
        .dock_bg        = 0x242933u,
        .dock_alpha     = 218,
        .menu_bg        = 0x2E3440u,
        .menu_alpha     = 244,
        .shadow         = 0x1A1E26u,
        .ok             = 0xA3BE8Cu,
        .warn           = 0xEBCB8Bu,
        .danger         = 0xBF616Au
    },
    /* 3: Solar Dusk */
    {
        .name           = "Solar Dusk",
        .dark           = true,
        .accent         = 0xFB923Cu,
        .accent_alt     = 0xEC4899u,
        .accent_soft    = 0x43202Bu,
        .win_bg         = 0x1C1423u,
        .win_alpha      = 242,
        .title_active   = 0x2B1E35u,
        .title_inactive = 0x211728u,
        .card_bg        = 0x291E32u,
        .card_hover     = 0x3A2945u,
        .sidebar_bg     = 0x140E19u,
        .border         = 0x4A3352u,
        .border_focus   = 0xFB923Cu,
        .highlight      = 0x9D6E8Fu,
        .text           = 0xFDF2F8u,
        .text_muted     = 0xD6B4C8u,
        .text_dim       = 0x8B6C82u,
        .dock_bg        = 0x140E19u,
        .dock_alpha     = 218,
        .menu_bg        = 0x1C1423u,
        .menu_alpha     = 244,
        .shadow         = 0x09050Du,
        .ok             = 0x34D399u,
        .warn           = 0xFBBF24u,
        .danger         = 0xF43F5Eu
    }
};

int g_theme_id = THEME_DARK_MICA;
const struct ui_theme *g_theme = &THEMES[THEME_DARK_MICA];

const struct ui_theme *gui_theme_get(int id) {
    if (id < 0 || id >= THEME_COUNT) id = 0;
    return &THEMES[id];
}

void gui_set_theme(int id) {
    if (id < 0 || id >= THEME_COUNT) id = 0;
    g_theme_id = id;
    g_theme = &THEMES[id];
}

void gui_toggle_theme(void) {
    if (g_theme->dark) {
        gui_set_theme(THEME_LIGHT_BLM);
        gui_build_wallpaper(WALL_HORIZON);
        g_wall_id = WALL_HORIZON;
    } else {
        gui_set_theme(THEME_DARK_MICA);
        gui_build_wallpaper(WALL_MIDNIGHT);
        g_wall_id = WALL_MIDNIGHT;
    }
}

uint32_t make_rgb(uint32_t r, uint32_t g, uint32_t b) {
    if (r > 255u) r = 255u;
    if (g > 255u) g = 255u;
    if (b > 255u) b = 255u;
    return (r << 16) | (g << 8) | b;
}

uint32_t blend_pixel(uint32_t dst, uint32_t src, uint8_t alpha) {
    if (alpha == 255u) return src;
    if (alpha == 0u) return dst;
    uint32_t a = alpha;
    uint32_t inv = 255u - a;
    uint32_t r = ((src >> 16) & 0xFFu) * a + ((dst >> 16) & 0xFFu) * inv + 128u;
    uint32_t g = ((src >> 8)  & 0xFFu) * a + ((dst >> 8)  & 0xFFu) * inv + 128u;
    uint32_t b = ( src        & 0xFFu) * a + ( dst        & 0xFFu) * inv + 128u;
    r = (r + (r >> 8)) >> 8;
    g = (g + (g >> 8)) >> 8;
    b = (b + (b >> 8)) >> 8;
    return (r << 16) | (g << 8) | b;
}

uint32_t add_rgb_scaled(uint32_t base, uint32_t glow, uint32_t strength255) {
    uint32_t br = (base >> 16) & 0xFFu;
    uint32_t bg = (base >> 8)  & 0xFFu;
    uint32_t bb =  base        & 0xFFu;
    uint32_t gr = ((glow >> 16) & 0xFFu) * strength255 / 255u;
    uint32_t gg = ((glow >> 8)  & 0xFFu) * strength255 / 255u;
    uint32_t gb = ( glow        & 0xFFu) * strength255 / 255u;
    return make_rgb(br + gr, bg + gg, bb + gb);
}

uint32_t lerp_rgb(uint32_t a, uint32_t b, uint32_t t255) {
    return blend_pixel(a, b, (uint8_t)t255);
}
