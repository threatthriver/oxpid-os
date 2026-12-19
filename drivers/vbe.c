#include <oxpid/gui.h>
#include <oxpid/io.h>

/* Bochs/QEMU VBE DISPI registers */
#define VBE_IOPORT_INDEX 0x01CEu
#define VBE_IOPORT_DATA  0x01CFu

#define VBE_IDX_ID          0x00u
#define VBE_IDX_XRES        0x01u
#define VBE_IDX_YRES        0x02u
#define VBE_IDX_BPP         0x03u
#define VBE_IDX_ENABLE      0x04u
#define VBE_IDX_BANK        0x05u
#define VBE_IDX_VIRT_WIDTH  0x06u
#define VBE_IDX_VIRT_HEIGHT 0x07u
#define VBE_IDX_X_OFFSET    0x08u
#define VBE_IDX_Y_OFFSET    0x09u

#define VBE_ENABLED     0x01u
#define VBE_LFB_ENABLED 0x40u

static uint32_t *g_fb = NULL;
static uint32_t  g_pitch_px = 0;

static void outl(uint16_t port, uint32_t val) {
    __asm__ volatile ("outl %0, %1" : : "a"(val), "Nd"(port));
}

static uint32_t inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static uint32_t pci_read32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset) {
    uint32_t addr = 0x80000000u
                  | ((uint32_t)bus << 16)
                  | ((uint32_t)slot << 11)
                  | ((uint32_t)func << 8)
                  | (offset & 0xFCu);
    outl(0xCF8u, addr);
    return inl(0xCFCu);
}

static uint32_t find_vbe_bar0(void) {
    for (uint8_t slot = 0; slot < 32; slot++) {
        uint32_t id = pci_read32(0, slot, 0, 0x00);
        uint16_t vendor = (uint16_t)(id & 0xFFFFu);
        uint16_t device = (uint16_t)((id >> 16) & 0xFFFFu);
        /* QEMU std VGA (1234:1111) or Bochs/VirtualBox VGA (80EE:BEEF) */
        if ((vendor == 0x1234u && device == 0x1111u) ||
            (vendor == 0x80EEu && device == 0xBEEFu)) {
            uint32_t bar0 = pci_read32(0, slot, 0, 0x10);
            return bar0 & ~0x0Fu;
        }
    }
    return 0xFD000000u; /* Standard QEMU fallback */
}

static void vbe_write(uint16_t idx, uint16_t val) {
    outw(VBE_IOPORT_INDEX, idx);
    outw(VBE_IOPORT_DATA, val);
}

static uint16_t vbe_read(uint16_t idx) {
    outw(VBE_IOPORT_INDEX, idx);
    return inw(VBE_IOPORT_DATA);
}

bool vbe_init(uint32_t width, uint32_t height, uint32_t bpp) {
    uint16_t id = vbe_read(VBE_IDX_ID);
    if (id < 0xB0C0u || id > 0xB0CFu) {
        return false;
    }

    uint32_t fb_phys = find_vbe_bar0();
    uint32_t fb_bytes = width * height * (bpp / 8u);

    vbe_write(VBE_IDX_ENABLE, 0);
    vbe_write(VBE_IDX_XRES, (uint16_t)width);
    vbe_write(VBE_IDX_YRES, (uint16_t)height);
    vbe_write(VBE_IDX_BPP, (uint16_t)bpp);
    vbe_write(VBE_IDX_VIRT_WIDTH, (uint16_t)width);
    vbe_write(VBE_IDX_VIRT_HEIGHT, (uint16_t)height);
    vbe_write(VBE_IDX_X_OFFSET, 0);
    vbe_write(VBE_IDX_Y_OFFSET, 0);
    vbe_write(VBE_IDX_ENABLE, VBE_ENABLED | VBE_LFB_ENABLED);

    paging_map_mmio(fb_phys, fb_bytes);
    g_fb = (uint32_t *)(uintptr_t)fb_phys;
    g_pitch_px = width;
    return true;
}

uint32_t *vbe_get_fb(void) {
    return g_fb;
}

uint32_t vbe_get_pitch_pixels(void) {
    return g_pitch_px;
}
