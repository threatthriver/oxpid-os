#ifndef OXPID_GUI_INTERNAL_H
#define OXPID_GUI_INTERNAL_H

#include <oxpid/gui.h>
#include <oxpid/types.h>

#define WIN_COUNT    9
#define DOCK_MARGIN  10
#define DOCK_HEIGHT  50
#define DOCK_BOTTOM  (DOCK_MARGIN + DOCK_HEIGHT)
#define TOPBAR_H     24
#define TITLE_H      34

/* App / Window IDs */
#define APP_SYS      0
#define APP_FILES    1
#define APP_TASKS    2
#define APP_TERM     3
#define APP_LOGS     4
#define APP_CALC     5
#define APP_NOTES    6
#define APP_CLOCK    7
#define APP_SETTINGS 8

/* Wallpapers */
#define WALL_MIDNIGHT 0
#define WALL_AURORA   1
#define WALL_HORIZON  2
#define WALL_SOLAR    3
#define WALL_COUNT    4

/* Themes */
#define THEME_DARK_MICA  0
#define THEME_LIGHT_BLM  1
#define THEME_NORD_FROST 2
#define THEME_SOLAR_DUSK 3
#define THEME_COUNT      4

struct ui_theme {
    const char *name;
    bool     dark;
    uint32_t accent;
    uint32_t accent_alt;
    uint32_t accent_soft;
    uint32_t win_bg;
    uint8_t  win_alpha;
    uint32_t title_active;
    uint32_t title_inactive;
    uint32_t card_bg;
    uint32_t card_hover;
    uint32_t sidebar_bg;
    uint32_t border;
    uint32_t border_focus;
    uint32_t highlight;
    uint32_t text;
    uint32_t text_muted;
    uint32_t text_dim;
    uint32_t dock_bg;
    uint8_t  dock_alpha;
    uint32_t menu_bg;
    uint8_t  menu_alpha;
    uint32_t shadow;
    uint32_t ok;
    uint32_t warn;
    uint32_t danger;
};

struct gui_win {
    const char *title;
    const char *short_name;
    const char *desc;
    int32_t x, y, w, h;
    int32_t rx, ry, rw, rh;
    bool open;
    bool minimized;
    bool maximized;
    bool dragging;
    int32_t drag_dx, drag_dy;
    int id;
};

/* Global framebuffer & state shared across GUI modules */
extern uint32_t g_backbuf[MAX_FB_WIDTH * MAX_FB_HEIGHT];
extern uint32_t g_wallpaper[MAX_FB_WIDTH * MAX_FB_HEIGHT];
extern const struct ui_theme *g_theme;
extern int g_theme_id;
extern int g_wall_id;
extern struct gui_win g_wins[WIN_COUNT];
extern int g_zorder[WIN_COUNT];
extern bool g_start_open;
extern bool g_ctx_open;
extern int32_t g_ctx_x;
extern int32_t g_ctx_y;
extern int g_selected_icon;
extern bool g_desktop_running;

/* theme.c */
const struct ui_theme *gui_theme_get(int id);
void gui_set_theme(int id);
void gui_toggle_theme(void);
uint32_t make_rgb(uint32_t r, uint32_t g, uint32_t b);
uint32_t blend_pixel(uint32_t dst, uint32_t src, uint8_t alpha);
uint32_t add_rgb_scaled(uint32_t base, uint32_t glow, uint32_t strength255);
uint32_t lerp_rgb(uint32_t a, uint32_t b, uint32_t t255);

/* gfx.c */
void memcpy32(uint32_t *dst, const uint32_t *src, uint32_t count);
void memset32(uint32_t *dst, uint32_t value, uint32_t count);
void restore_rect_to_fb(uint32_t *fb, int32_t x, int32_t y, int32_t w, int32_t h);
void put_px(int32_t x, int32_t y, uint32_t color);
void put_px_alpha(int32_t x, int32_t y, uint32_t color, uint8_t alpha);
void fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
void fill_rect_alpha(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, uint8_t alpha);
void fill_rect_vgrad(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c0, uint32_t c1);
void draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
void draw_thick_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
void fill_round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha);
void fill_round_rect_top(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha);
void draw_round_rect_border(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color, uint8_t alpha);
void fill_circle_aa(int32_t cx, int32_t cy, int32_t r, uint32_t color, uint8_t alpha);
void draw_circle_outline(int32_t cx, int32_t cy, int32_t r, uint32_t color, uint8_t alpha);
void draw_ring_gauge(int32_t cx, int32_t cy, int32_t r_out, int32_t r_in, uint32_t pct, uint32_t fg, uint32_t bg);
void draw_soft_shadow(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, bool strong);
void draw_metric_card(int32_t x, int32_t y, int32_t w, int32_t h,
                      const char *label, const char *val, const char *sub, uint32_t accent);

/* text.c */
void draw_char(int32_t x, int32_t y, char c, uint32_t color, int scale);
void draw_text(int32_t x, int32_t y, const char *s, uint32_t color, int scale);
void draw_text_clipped(int32_t x, int32_t y, int32_t max_x, int32_t max_y,
                       const char *s, uint32_t color, int scale);
void draw_text_shadow(int32_t x, int32_t y, const char *s, uint32_t color, uint32_t shadow);
void draw_text_centered(int32_t cx, int32_t y, const char *s, uint32_t color, int scale);
void draw_text_trunc(int32_t x, int32_t y, int32_t max_chars, const char *s, uint32_t color);
void draw_text_tail(int32_t x, int32_t y, int32_t w, int32_t h,
                    const char *text, uint32_t default_color, bool color_logs);
int32_t text_width(const char *s, int scale);
void str_cpy(char *dst, const char *src);
void str_cat(char *dst, const char *src, size_t max_len);
void uint_to_str(uint32_t v, char *out);
void int_to_str(int32_t v, char *out);

/* wallpaper.c */
void gui_build_wallpaper(int id);
void gui_set_wallpaper(int id);
const char *gui_wallpaper_name(int id);

/* icons.c */
void draw_oxpid_logo(int32_t x, int32_t y, int32_t sz, uint32_t c1, uint32_t c2);
void draw_app_icon(int id, int32_t x, int32_t y, int32_t sz);
void draw_theme_icon(int32_t cx, int32_t cy, bool dark, uint32_t color);
void draw_cursor_to_fb(uint32_t *fb, int32_t mx, int32_t my);

/* desktop.c window management helpers */
void gui_bring_to_front(int id);
int  gui_top_open_win(void);
void gui_toggle_maximize(struct gui_win *w);
void gui_open_app(int id);

/* shell_ui.c */
int32_t dock_x(void);
int32_t dock_w(void);
int32_t dock_y(void);
void draw_topbar(int32_t mx, int32_t my);
void draw_desktop_icons(int32_t mx, int32_t my);
void draw_window(const struct gui_win *w, bool focused, int32_t mx, int32_t my);
void draw_dock_and_tray(int32_t mx, int32_t my);
void draw_start_menu(int32_t mx, int32_t my);
void draw_ctx_menu(int32_t mx, int32_t my);
bool handle_topbar_click(int32_t mx, int32_t my);
bool handle_dock_click(int32_t mx, int32_t my);
bool handle_start_menu_click(int32_t mx, int32_t my);
bool handle_ctx_menu_click(int32_t mx, int32_t my);
bool handle_desktop_icon_click(int32_t mx, int32_t my);

/* App modules */
void app_system_init(void);
void app_system_draw(const struct gui_win *w, int32_t mx, int32_t my);
void app_system_click(const struct gui_win *w, int32_t mx, int32_t my);

void app_files_init(void);
void app_files_refresh(void);
void app_files_draw(const struct gui_win *w, int32_t mx, int32_t my);
void app_files_click(const struct gui_win *w, int32_t mx, int32_t my);

void app_tasks_init(void);
void app_tasks_sample(void);
void app_tasks_draw(const struct gui_win *w);

void app_term_init(void);
void app_term_draw(const struct gui_win *w, bool focused, int32_t mx, int32_t my);
void app_term_click(const struct gui_win *w, int32_t mx, int32_t my);
void app_term_key(char kc);

void app_logs_init(void);
void app_logs_refresh(void);
void app_logs_draw(const struct gui_win *w, int32_t mx, int32_t my);
void app_logs_click(const struct gui_win *w, int32_t mx, int32_t my);

void app_calc_init(void);
void app_calc_draw(const struct gui_win *w, int32_t mx, int32_t my);
void app_calc_click(const struct gui_win *w, int32_t mx, int32_t my);
void app_calc_key(char kc);

void app_notes_init(void);
void app_notes_draw(const struct gui_win *w, bool focused, int32_t mx, int32_t my);
void app_notes_click(const struct gui_win *w, int32_t mx, int32_t my);
void app_notes_key(char kc);

void app_clock_draw(const struct gui_win *w);

void app_settings_draw(const struct gui_win *w, int32_t mx, int32_t my);
void app_settings_click(const struct gui_win *w, int32_t mx, int32_t my);

#endif /* OXPID_GUI_INTERNAL_H */
