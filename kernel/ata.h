#ifndef BITLANG_ATA_H
#define BITLANG_ATA_H

#include "types.h"

/* Primary ATA bus, master drive, 28-bit LBA PIO (512-byte sectors) */
bool ata_read_sector(uint32_t lba, uint8_t *buf512);
bool ata_write_sector(uint32_t lba, const uint8_t *buf512);

#endif /* BITLANG_ATA_H */
