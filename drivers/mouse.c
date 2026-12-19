#include <oxpid/mouse.h>
#include <oxpid/arch.h>
#include <oxpid/io.h>

static volatile struct mouse_state g_mouse = {512, 384, false, false, false};
static int32_t g_max_w = 1024;
static int32_t g_max_h = 768;
static uint8_t g_cycle = 0;
static int8_t  g_packet[3];

static void mouse_wait_write(void) {
    uint32_t timeout = 100000u;
    while ((inb(0x64) & 0x02u) && timeout--) {
    }
}

static void mouse_wait_read(void) {
    uint32_t timeout = 100000u;
    while (!(inb(0x64) & 0x01u) && timeout--) {
    }
}

static void mouse_write(uint8_t val) {
    mouse_wait_write();
    outb(0x64, 0xD4);
    mouse_wait_write();
    outb(0x60, val);
}

static uint8_t mouse_read(void) {
    mouse_wait_read();
    return inb(0x60);
}

static void mouse_irq(struct int_frame *frame) {
    uint8_t data = inb(0x60);
    (void)frame;

    if (g_cycle == 0 && !(data & 0x08u)) {
        return; /* Keep packet sync */
    }
    g_packet[g_cycle++] = (int8_t)data;
    if (g_cycle == 3) {
        g_cycle = 0;
        uint8_t flags = (uint8_t)g_packet[0];
        if ((flags & 0xC0u) != 0) {
            return; /* Overflow packet */
        }
        int32_t dx = (int32_t)g_packet[1];
        int32_t dy = (int32_t)g_packet[2];

        g_mouse.left   = (flags & 0x01u) != 0;
        g_mouse.right  = (flags & 0x02u) != 0;
        g_mouse.middle = (flags & 0x04u) != 0;

        int32_t nx = g_mouse.x + dx;
        int32_t ny = g_mouse.y - dy;
        if (nx < 0) nx = 0;
        if (ny < 0) ny = 0;
        if (nx >= g_max_w) nx = g_max_w - 1;
        if (ny >= g_max_h) ny = g_max_h - 1;
        g_mouse.x = nx;
        g_mouse.y = ny;
    }
}

void mouse_init(int32_t max_w, int32_t max_h) {
    g_max_w = max_w;
    g_max_h = max_h;
    g_mouse.x = max_w / 2;
    g_mouse.y = max_h / 2;
    g_cycle = 0;

    /* Enable auxiliary PS/2 mouse device */
    mouse_wait_write();
    outb(0x64, 0xA8);

    /* Enable IRQ12 in controller config byte */
    mouse_wait_write();
    outb(0x64, 0x20);
    mouse_wait_read();
    uint8_t status = (uint8_t)(inb(0x60) | 0x02u);
    mouse_wait_write();
    outb(0x64, 0x60);
    mouse_wait_write();
    outb(0x60, status);

    /* Set defaults and enable packet streaming */
    mouse_write(0xF6);
    (void)mouse_read();
    mouse_write(0xF4);
    (void)mouse_read();

    irq_install_handler(12, mouse_irq);
}

void mouse_get_state(struct mouse_state *out) {
    out->x      = g_mouse.x;
    out->y      = g_mouse.y;
    out->left   = g_mouse.left;
    out->right  = g_mouse.right;
    out->middle = g_mouse.middle;
}
