#ifndef OXPID_NET_H
#define OXPID_NET_H

#include <oxpid/types.h>

#define NET_MAX_FRAME 1536u

struct net_stats {
    bool     up;
    uint8_t  mac[6];
    uint32_t rx_packets;
    uint32_t tx_packets;
    uint32_t rx_bytes;
    uint32_t tx_bytes;
    uint32_t arp_seen;
    uint32_t ip_seen;
};

bool rtl8139_init(void);
bool rtl8139_is_up(void);
void rtl8139_get_mac(uint8_t out[6]);
bool rtl8139_send(const void *data, uint16_t len);
void rtl8139_poll(void);

void net_init(void);
void net_handle_rx(const uint8_t *frame, uint16_t len);
void net_get_stats(struct net_stats *out);
void net_format_mac(const uint8_t mac[6], char out[18]);

#endif /* OXPID_NET_H */
