#ifndef BITLANG_BITFS_H
#define BITLANG_BITFS_H

#include "types.h"

/*
 * BitFS v0.1 - Minimal from-scratch raw-disk persistence format for Bit Lang OS.
 * Stores a superblock on LBA 1 and raw SMB data payload on LBA 2..N.
 */
#define BITFS_MAGIC 0x53465442u /* "BTFS" */

bool bitfs_save(const void *data, uint32_t size_bytes);
bool bitfs_load(void *out_data, uint32_t max_bytes, uint32_t *out_size);

#endif /* BITLANG_BITFS_H */
