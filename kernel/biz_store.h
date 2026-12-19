#ifndef BITLANG_BIZ_STORE_H
#define BITLANG_BIZ_STORE_H

#include "types.h"

#define MAX_ITEMS    32
#define MAX_INVOICES 32
#define NAME_LEN     24

struct inventory_item {
    char     name[NAME_LEN];
    uint32_t qty;
    uint32_t unit_price; /* INR integer */
};

struct invoice_entry {
    uint32_t id;
    char     party[NAME_LEN];
    uint32_t base_amount;
    uint32_t gst_rate;
    uint32_t tax_amount;
    uint32_t total_amount;
};

void biz_store_init(void);

bool biz_inv_add(const char *name, uint32_t qty, uint32_t price);
size_t biz_inv_count(void);
const struct inventory_item *biz_inv_get(size_t index);

bool biz_bill_add(const char *party, uint32_t base_amount, uint32_t gst_rate, struct invoice_entry *out);
size_t biz_bill_count(void);
const struct invoice_entry *biz_bill_get(size_t index);

bool biz_store_save(void);
bool biz_store_load(void);

#endif /* BITLANG_BIZ_STORE_H */
