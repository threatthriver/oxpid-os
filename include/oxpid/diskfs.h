#ifndef OXPID_DISKFS_H
#define OXPID_DISKFS_H

#include <oxpid/types.h>

/* OXPIDFS v1.0 — Minimal persistent raw-disk format on primary ATA master */
#define OXPIDFS_MAGIC 0x5346584Fu /* "OXFS" */

bool diskfs_save_blob(uint32_t slot, const void *data, uint32_t len);
bool diskfs_load_blob(uint32_t slot, void *out, uint32_t max_len, uint32_t *out_len);
bool diskfs_sync_all(void);
bool diskfs_load_all(void);

#endif /* OXPID_DISKFS_H */
