#ifndef OXPID_GUI_H
#define OXPID_GUI_H

#include <oxpid/types.h>

#define FB_WIDTH  1024u
#define FB_HEIGHT 768u

bool vbe_init(uint32_t width, uint32_t height, uint32_t bpp);
uint32_t *vbe_get_fb(void);
uint32_t  vbe_get_pitch_pixels(void);

/* Dynamically identity-map a 4 MiB region for MMIO/framebuffer */
void paging_map_mmio(uint32_t phys_addr, uint32_t size_bytes);

/* Launch the Windows 11-style graphical desktop */
void oxpid_desktop_run(void);

#endif /* OXPID_GUI_H */
