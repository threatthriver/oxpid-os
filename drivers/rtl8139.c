/*
 * OXPID OS - Realtek RTL8139 PCI Fast Ethernet Driver
 * Supports QEMU `-netdev user,id=n0 -device rtl8139,netdev=n0`.
 */

#include <oxpid/net.h>
#include <oxpid/io.h>
#include <oxpid/arch.h>
#include <oxpid/string.h>

#define PCI_CONFIG_ADDR 0xCF8u
#define PCI_CONFIG_DATA 0xCFCu

#define RTL_VENDOR_ID   0x10ECu
#define RTL_DEVICE_ID   0x8139u

/* RTL8139 register offsets (relative to I/O BAR0) */
#define RTL_REG_IDR0    0x00u /* MAC address bytes 0..5 */
#define RTL_REG_TSD0    0x10u /* Transmit Status Descriptor 0..3 */
#define RTL_REG_TSAD0   0x20u /* Transmit Start Address 0..3 */
#define RTL_REG_RBSTART 0x30u /* Receive Buffer Start Address */
#define RTL_REG_CMD     0x37u /* Command register */
#define RTL_REG_CAPR    0x38u /* Current Address of Packet Read */
#define RTL_REG_IMR     0x3Cu /* Interrupt Mask Register */
#define RTL_REG_ISR     0x3Eu /* Interrupt Status Register */
#define RTL_REG_TCR     0x40u /* Transmit Configuration Register */
#define RTL_REG_RCR     0x44u /* Receive Configuration Register */
#define RTL_REG_CONFIG1 0x52u /* Configuration Register 1 */

#define RTL_CMD_RE      (1u << 3)
#define RTL_CMD_TE      (1u << 2)
#define RTL_CMD_RST     (1u << 4)
#define RTL_CMD_BUFE    (1u << 0)

#define RTL_ISR_ROK     (1u << 0)
#define RTL_ISR_TOK     (1u << 2)

#define RTL_RX_BUF_SIZE (8192u + 16u + 1500u)

static bool     g_up = false;
static uint16_t g_iobase = 0;
static uint8_t  g_irq = 0;
static uint8_t  g_mac[6];
static uint8_t  g_tx_idx = 0;
static uint16_t g_rx_off = 0;

static uint8_t g_rx_buf[RTL_RX_BUF_SIZE] __attribute__((aligned(4096)));
static uint8_t g_tx_buf[4][NET_MAX_FRAME] __attribute__((aligned(16)));

static uint32_t pci_inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static void pci_outl(uint16_t port, uint32_t val) {
    __asm__ volatile ("outl %0, %1" : : "a"(val), "Nd"(port));
}

static uint32_t pci_read32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset) {
    uint32_t addr = 0x80000000u
                  | ((uint32_t)bus << 16)
                  | ((uint32_t)slot << 11)
                  | ((uint32_t)func << 8)
                  | (offset & 0xFCu);
    pci_outl(PCI_CONFIG_ADDR, addr);
    return pci_inl(PCI_CONFIG_DATA);
}

static void pci_write32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint32_t val) {
    uint32_t addr = 0x80000000u
                  | ((uint32_t)bus << 16)
                  | ((uint32_t)slot << 11)
                  | ((uint32_t)func << 8)
                  | (offset & 0xFCu);
    pci_outl(PCI_CONFIG_ADDR, addr);
    pci_outl(PCI_CONFIG_DATA, val);
}

static void rtl8139_drain_rx(void) {
    while ((inb((uint16_t)(g_iobase + RTL_REG_CMD)) & RTL_CMD_BUFE) == 0u) {
        uint8_t *pkt = &g_rx_buf[g_rx_off];
        uint16_t status = (uint16_t)pkt[0] | ((uint16_t)pkt[1] << 8);
        uint16_t len    = (uint16_t)pkt[2] | ((uint16_t)pkt[3] << 8);

        if ((status & 0x0001u) && len >= 18u && len <= NET_MAX_FRAME + 4u) {
            /* Strip 4-byte Ethernet CRC */
            net_handle_rx(pkt + 4, (uint16_t)(len - 4u));
        }

        /* Advance ring pointer (4-byte aligned, skipping 4-byte header) */
        g_rx_off = (uint16_t)((g_rx_off + len + 4u + 3u) & ~3u);
        if (g_rx_off >= 8192u) {
            g_rx_off = (uint16_t)(g_rx_off - 8192u);
        }
        outw((uint16_t)(g_iobase + RTL_REG_CAPR), (uint16_t)(g_rx_off - 16u));
    }
}

static void rtl8139_irq_handler(struct int_frame *frame) {
    (void)frame;
    if (!g_up) return;
    uint16_t isr = inw((uint16_t)(g_iobase + RTL_REG_ISR));
    if (isr & RTL_ISR_ROK) {
        rtl8139_drain_rx();
    }
    /* Clear all handled interrupt bits */
    if (isr != 0u) {
        outw((uint16_t)(g_iobase + RTL_REG_ISR), isr);
    }
}

bool rtl8139_init(void) {
    uint8_t found_slot = 0xFFu;
    for (uint8_t slot = 0; slot < 32; slot++) {
        uint32_t id = pci_read32(0, slot, 0, 0x00);
        uint16_t vendor = (uint16_t)(id & 0xFFFFu);
        uint16_t device = (uint16_t)((id >> 16) & 0xFFFFu);
        if (vendor == RTL_VENDOR_ID && device == RTL_DEVICE_ID) {
            found_slot = slot;
            break;
        }
    }
    if (found_slot == 0xFFu) {
        return false;
    }

    /* Enable PCI I/O space + Bus Mastering (DMA) */
    uint32_t cmd = pci_read32(0, found_slot, 0, 0x04);
    cmd |= 0x05u;
    pci_write32(0, found_slot, 0, 0x04, cmd);

    uint32_t bar0 = pci_read32(0, found_slot, 0, 0x10);
    g_iobase = (uint16_t)(bar0 & 0xFFFCu);
    g_irq = (uint8_t)(pci_read32(0, found_slot, 0, 0x3C) & 0xFFu);

    /* Power on */
    outb((uint16_t)(g_iobase + RTL_REG_CONFIG1), 0x00u);

    /* Software reset */
    outb((uint16_t)(g_iobase + RTL_REG_CMD), RTL_CMD_RST);
    uint32_t timeout = 100000u;
    while ((inb((uint16_t)(g_iobase + RTL_REG_CMD)) & RTL_CMD_RST) && timeout--) {
    }
    if (timeout == 0u) {
        return false;
    }

    /* Read MAC address */
    for (int i = 0; i < 6; i++) {
        g_mac[i] = inb((uint16_t)(g_iobase + RTL_REG_IDR0 + (uint16_t)i));
    }

    memset(g_rx_buf, 0, sizeof(g_rx_buf));
    memset(g_tx_buf, 0, sizeof(g_tx_buf));
    g_tx_idx = 0;
    g_rx_off = 0;

    /* Set RX ring buffer address */
    pci_outl((uint16_t)(g_iobase + RTL_REG_RBSTART), (uint32_t)(uintptr_t)g_rx_buf);

    /* Enable ROK + TOK interrupts */
    outw((uint16_t)(g_iobase + RTL_REG_IMR), RTL_ISR_ROK | RTL_ISR_TOK);

    /* RCR: Accept broadcast, multicast, physical match, all packets + wrap */
    pci_outl((uint16_t)(g_iobase + RTL_REG_RCR), 0x0000008Fu);

    /* Enable RX and TX */
    outb((uint16_t)(g_iobase + RTL_REG_CMD), RTL_CMD_RE | RTL_CMD_TE);

    if (g_irq > 0 && g_irq < 16) {
        irq_install_handler(g_irq, rtl8139_irq_handler);
    }

    g_up = true;
    return true;
}

bool rtl8139_is_up(void) {
    return g_up;
}

void rtl8139_get_mac(uint8_t out[6]) {
    memcpy(out, g_mac, 6);
}

bool rtl8139_send(const void *data, uint16_t len) {
    if (!g_up || !data || len == 0 || len > NET_MAX_FRAME) {
        return false;
    }
    uint8_t slot = g_tx_idx;
    g_tx_idx = (uint8_t)((g_tx_idx + 1u) & 3u);

    memcpy(g_tx_buf[slot], data, len);
    uint16_t pad_len = (len < 60u) ? 60u : len;
    if (pad_len > len) {
        memset(g_tx_buf[slot] + len, 0, (size_t)(pad_len - len));
    }

    pci_outl((uint16_t)(g_iobase + RTL_REG_TSAD0 + slot * 4u),
             (uint32_t)(uintptr_t)g_tx_buf[slot]);
    pci_outl((uint16_t)(g_iobase + RTL_REG_TSD0 + slot * 4u), (uint32_t)pad_len);
    return true;
}

void rtl8139_poll(void) {
    if (g_up) {
        rtl8139_drain_rx();
    }
}
