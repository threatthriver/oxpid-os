#ifndef OXPID_BIZ_H
#define OXPID_BIZ_H

#include <oxpid/types.h>

#define BIZ_MAX_ITEMS 32
#define BIZ_MAX_BILLS 32
#define BIZ_NAME_LEN  24

struct biz_item {
    char     name[BIZ_NAME_LEN];
    uint32_t qty;
    uint32_t price;
};

struct biz_bill {
    uint32_t id;
    char     party[BIZ_NAME_LEN];
    uint32_t base;
    uint32_t gst_rate;
    uint32_t tax;
    uint32_t total;
};

void     biz_init(void);
bool     biz_inv_add(const char *name, uint32_t qty, uint32_t price);
bool     biz_inv_rm(const char *name);
void     biz_inv_list(void);
bool     biz_bill_add(const char *party, uint32_t base, uint32_t gst_rate, struct biz_bill *out);
void     biz_bill_list(void);
uint32_t biz_export_snapshot(uint8_t *buf, uint32_t max_len);
bool     biz_import_snapshot(const uint8_t *buf, uint32_t len);

#endif /* OXPID_BIZ_H */
