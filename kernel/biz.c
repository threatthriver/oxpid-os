#include <oxpid/biz.h>
#include <oxpid/console.h>
#include <oxpid/string.h>

struct biz_snapshot {
    uint32_t item_count;
    uint32_t bill_count;
    uint32_t next_id;
    struct biz_item items[BIZ_MAX_ITEMS];
    struct biz_bill bills[BIZ_MAX_BILLS];
};

static struct biz_snapshot g_biz;

static void copy_name(char *dst, const char *src, size_t max_len) {
    size_t i = 0;
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

void biz_init(void) {
    memset(&g_biz, 0, sizeof(g_biz));
    g_biz.next_id = 1001u;
    biz_inv_add("LED_Bulb_9W", 120, 85);
    biz_inv_add("Copper_Wire", 15, 1450);
    biz_inv_add("PVC_Pipe_2m", 40, 210);
}

bool biz_inv_add(const char *name, uint32_t qty, uint32_t price) {
    if (name == NULL || name[0] == '\0') {
        return false;
    }
    for (uint32_t i = 0; i < g_biz.item_count; i++) {
        if (strcmp(g_biz.items[i].name, name) == 0) {
            g_biz.items[i].qty += qty;
            g_biz.items[i].price = price;
            return true;
        }
    }
    if (g_biz.item_count >= BIZ_MAX_ITEMS) {
        return false;
    }
    copy_name(g_biz.items[g_biz.item_count].name, name, BIZ_NAME_LEN);
    g_biz.items[g_biz.item_count].qty = qty;
    g_biz.items[g_biz.item_count].price = price;
    g_biz.item_count++;
    return true;
}

bool biz_inv_rm(const char *name) {
    for (uint32_t i = 0; i < g_biz.item_count; i++) {
        if (strcmp(g_biz.items[i].name, name) == 0) {
            for (uint32_t j = i; j + 1 < g_biz.item_count; j++) {
                g_biz.items[j] = g_biz.items[j + 1];
            }
            g_biz.item_count--;
            return true;
        }
    }
    return false;
}

void biz_inv_list(void) {
    if (g_biz.item_count == 0) {
        kprintf("(inventory empty)\n");
        return;
    }
    kprintf("ITEM                     QTY    PRICE(INR)\n");
    kprintf("------------------------------------------\n");
    for (uint32_t i = 0; i < g_biz.item_count; i++) {
        const struct biz_item *it = &g_biz.items[i];
        size_t len = strlen(it->name);
        kprintf("%s", it->name);
        while (len++ < 25) {
            kprintf(" ");
        }
        kprintf("%u\t%u%s\n", it->qty, it->price, (it->qty < 20) ? "  [LOW]" : "");
    }
}

bool biz_bill_add(const char *party, uint32_t base, uint32_t gst_rate, struct biz_bill *out) {
    if (party == NULL || party[0] == '\0' || g_biz.bill_count >= BIZ_MAX_BILLS) {
        return false;
    }
    struct biz_bill *b = &g_biz.bills[g_biz.bill_count++];
    b->id = g_biz.next_id++;
    copy_name(b->party, party, BIZ_NAME_LEN);
    b->base = base;
    b->gst_rate = gst_rate;
    b->tax = (base * gst_rate) / 100u;
    b->total = base + b->tax;
    if (out != NULL) {
        *out = *b;
    }
    return true;
}

void biz_bill_list(void) {
    if (g_biz.bill_count == 0) {
        kprintf("(no invoices yet)\n");
        return;
    }
    kprintf("ID     PARTY                BASE     GST      TOTAL(INR)\n");
    kprintf("--------------------------------------------------------\n");
    for (uint32_t i = 0; i < g_biz.bill_count; i++) {
        const struct biz_bill *b = &g_biz.bills[i];
        size_t len = strlen(b->party);
        kprintf("%u   %s", b->id, b->party);
        while (len++ < 21) {
            kprintf(" ");
        }
        kprintf("%u     %u     %u\n", b->base, b->tax, b->total);
    }
}

uint32_t biz_export_snapshot(uint8_t *buf, uint32_t max_len) {
    if (max_len < sizeof(g_biz)) {
        return 0;
    }
    memcpy(buf, &g_biz, sizeof(g_biz));
    return (uint32_t)sizeof(g_biz);
}

bool biz_import_snapshot(const uint8_t *buf, uint32_t len) {
    if (len != sizeof(g_biz)) {
        return false;
    }
    const struct biz_snapshot *s = (const struct biz_snapshot *)buf;
    if (s->item_count > BIZ_MAX_ITEMS || s->bill_count > BIZ_MAX_BILLS) {
        return false;
    }
    memcpy(&g_biz, s, sizeof(g_biz));
    return true;
}
