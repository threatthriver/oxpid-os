/*
 * OXPID OS - Minimal Networking Core (Ethernet / ARP / IPv4 counters)
 */

#include <oxpid/net.h>
#include <oxpid/console.h>
#include <oxpid/string.h>

static struct net_stats g_stats;

static char hex_digit(uint8_t v) {
    return (v < 10u) ? (char)('0' + v) : (char)('a' + (v - 10u));
}

void net_format_mac(const uint8_t mac[6], char out[18]) {
    int p = 0;
    for (int i = 0; i < 6; i++) {
        out[p++] = hex_digit((uint8_t)(mac[i] >> 4));
        out[p++] = hex_digit((uint8_t)(mac[i] & 0x0Fu));
        if (i < 5) out[p++] = ':';
    }
    out[p] = '\0';
}

void net_init(void) {
    memset(&g_stats, 0, sizeof(g_stats));
    if (rtl8139_init()) {
        g_stats.up = true;
        rtl8139_get_mac(g_stats.mac);
        char mac_s[18];
        net_format_mac(g_stats.mac, mac_s);
        kprintf("[ OK ] RTL8139 NIC online (MAC %s)\n", mac_s);
    } else {
        kprintf("[ -- ] No RTL8139 NIC detected (networking disabled)\n");
    }
}

void net_handle_rx(const uint8_t *frame, uint16_t len) {
    if (!frame || len < 14u) return;
    g_stats.rx_packets++;
    g_stats.rx_bytes += len;

    uint16_t ethertype = (uint16_t)(((uint16_t)frame[12] << 8) | frame[13]);
    if (ethertype == 0x0806u) {
        g_stats.arp_seen++;
    } else if (ethertype == 0x0800u) {
        g_stats.ip_seen++;
    }
}

void net_get_stats(struct net_stats *out) {
    if (!out) return;
    *out = g_stats;
}
