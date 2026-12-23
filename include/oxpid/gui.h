#ifndef OXPID_GUI_H
#define OXPID_GUI_H

#include <oxpid/types.h>

#define MAX_FB_WIDTH      1920u
#define MAX_FB_HEIGHT     1200u
#define DEFAULT_FB_WIDTH  1280u
#define DEFAULT_FB_HEIGHT 800u

extern uint32_t g_fb_width;
extern uint32_t g_fb_height;

#define FB_WIDTH  g_fb_width
#define FB_HEIGHT g_fb_height

void gui_set_resolution(uint32_t width, uint32_t height);

bool vbe_init(uint32_t width, uint32_t height, uint32_t bpp);
uint32_t *vbe_get_fb(void);
uint32_t  vbe_get_pitch_pixels(void);

/* Dynamically identity-map a 4 MiB region for MMIO/framebuffer */
void paging_map_mmio(uint32_t phys_addr, uint32_t size_bytes);

/* Launch the Windows 11-style graphical desktop */
void oxpid_desktop_run(void);

#endif /* OXPID_GUI_H */
