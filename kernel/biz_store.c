#include "biz_store.h"
#include "bitfs.h"
#include "string.h"

struct biz_snapshot {
    uint32_t inv_count;
    uint32_t invoice_count;
    uint32_t next_invoice_id;
    struct inventory_item items[MAX_ITEMS];
    struct invoice_entry  bills[MAX_INVOICES];
};

static struct inventory_item inv_items[MAX_ITEMS];
static size_t inv_count = 0;

static struct invoice_entry invoices[MAX_INVOICES];
static size_t invoice_count = 0;
static uint32_t next_invoice_id = 1001;

void biz_store_init(void) {
    inv_count = 0;
    invoice_count = 0;
    next_invoice_id = 1001;

    /* Preload sample Indian SMB stock items */
    biz_inv_add("LED_Bulb_9W", 120, 85);
    biz_inv_add("Copper_Wire", 15, 1450);
    biz_inv_add("PVC_Pipe_2m", 40, 210);
}

bool biz_inv_add(const char *name, uint32_t qty, uint32_t price) {
    size_t i;
    if (name == NULL || name[0] == '\0') {
        return false;
    }
    /* Update existing item if name matches */
    for (i = 0; i < inv_count; i++) {
        if (strcmp(inv_items[i].name, name) == 0) {
            inv_items[i].qty += qty;
            inv_items[i].unit_price = price;
            return true;
        }
    }
    if (inv_count >= MAX_ITEMS) {
        return false;
    }
    strncpy_safe(inv_items[inv_count].name, name, NAME_LEN);
    inv_items[inv_count].qty = qty;
    inv_items[inv_count].unit_price = price;
    inv_count++;
    return true;
}

size_t biz_inv_count(void) {
    return inv_count;
}

const struct inventory_item *biz_inv_get(size_t index) {
    if (index >= inv_count) {
        return NULL;
    }
    return &inv_items[index];
}

bool biz_bill_add(const char *party, uint32_t base_amount, uint32_t gst_rate, struct invoice_entry *out) {
    struct invoice_entry *entry;
    if (party == NULL || party[0] == '\0' || invoice_count >= MAX_INVOICES) {
        return false;
    }
    entry = &invoices[invoice_count++];
    entry->id = next_invoice_id++;
    strncpy_safe(entry->party, party, NAME_LEN);
    entry->base_amount = base_amount;
    entry->gst_rate = gst_rate;
    entry->tax_amount = (base_amount * gst_rate) / 100;
    entry->total_amount = base_amount + entry->tax_amount;
    if (out != NULL) {
        *out = *entry;
    }
    return true;
}

size_t biz_bill_count(void) {
    return invoice_count;
}

const struct invoice_entry *biz_bill_get(size_t index) {
    if (index >= invoice_count) {
        return NULL;
    }
    return &invoices[index];
}

bool biz_store_save(void) {
    static struct biz_snapshot snap;
    size_t i;
    snap.inv_count = (uint32_t)inv_count;
    snap.invoice_count = (uint32_t)invoice_count;
    snap.next_invoice_id = next_invoice_id;
    for (i = 0; i < MAX_ITEMS; i++) {
        snap.items[i] = inv_items[i];
    }
    for (i = 0; i < MAX_INVOICES; i++) {
        snap.bills[i] = invoices[i];
    }
    return bitfs_save(&snap, (uint32_t)sizeof(snap));
}

bool biz_store_load(void) {
    static struct biz_snapshot snap;
    uint32_t loaded = 0;
    size_t i;
    if (!bitfs_load(&snap, (uint32_t)sizeof(snap), &loaded)) {
        return false;
    }
    if (loaded != sizeof(snap) || snap.inv_count > MAX_ITEMS || snap.invoice_count > MAX_INVOICES) {
        return false;
    }
    inv_count = snap.inv_count;
    invoice_count = snap.invoice_count;
    next_invoice_id = snap.next_invoice_id;
    for (i = 0; i < MAX_ITEMS; i++) {
        inv_items[i] = snap.items[i];
    }
    for (i = 0; i < MAX_INVOICES; i++) {
        invoices[i] = snap.bills[i];
    }
    return true;
}
