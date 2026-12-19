#ifndef OXPID_ATA_H
#define OXPID_ATA_H

#include <oxpid/types.h>

bool ata_read_sector(uint32_t lba, uint8_t *buf512);
bool ata_write_sector(uint32_t lba, const uint8_t *buf512);

#endif /* OXPID_ATA_H */
