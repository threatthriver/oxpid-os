#include "bitfs.h"
#include "ata.h"
#include "string.h"

#define BITFS_SUPERBLOCK_LBA 1
#define BITFS_DATA_START_LBA 2
#define SECTOR_SIZE          512

struct bitfs_superblock {
    uint32_t magic;
    uint32_t version;
    uint32_t data_bytes;
    uint32_t sector_count;
};

bool bitfs_save(const void *data, uint32_t size_bytes) {
    uint8_t sector[SECTOR_SIZE];
    struct bitfs_superblock sb;
    uint32_t sectors = (size_bytes + SECTOR_SIZE - 1) / SECTOR_SIZE;
    uint32_t s;
    const uint8_t *src = (const uint8_t *)data;

    sb.magic = BITFS_MAGIC;
    sb.version = 1;
    sb.data_bytes = size_bytes;
    sb.sector_count = sectors;

    memset(sector, 0, SECTOR_SIZE);
    for (s = 0; s < sizeof(sb); s++) {
        sector[s] = ((const uint8_t *)&sb)[s];
    }
    if (!ata_write_sector(BITFS_SUPERBLOCK_LBA, sector)) {
        return false;
    }

    for (s = 0; s < sectors; s++) {
        uint32_t i;
        uint32_t offset = s * SECTOR_SIZE;
        memset(sector, 0, SECTOR_SIZE);
        for (i = 0; i < SECTOR_SIZE && (offset + i) < size_bytes; i++) {
            sector[i] = src[offset + i];
        }
        if (!ata_write_sector(BITFS_DATA_START_LBA + s, sector)) {
            return false;
        }
    }
    return true;
}

bool bitfs_load(void *out_data, uint32_t max_bytes, uint32_t *out_size) {
    uint8_t sector[SECTOR_SIZE];
    struct bitfs_superblock sb;
    uint32_t s, i;
    uint8_t *dst = (uint8_t *)out_data;

    if (!ata_read_sector(BITFS_SUPERBLOCK_LBA, sector)) {
        return false;
    }
    for (i = 0; i < sizeof(sb); i++) {
        ((uint8_t *)&sb)[i] = sector[i];
    }
    if (sb.magic != BITFS_MAGIC || sb.data_bytes > max_bytes) {
        return false;
    }

    for (s = 0; s < sb.sector_count; s++) {
        uint32_t offset = s * SECTOR_SIZE;
        if (!ata_read_sector(BITFS_DATA_START_LBA + s, sector)) {
            return false;
        }
        for (i = 0; i < SECTOR_SIZE && (offset + i) < sb.data_bytes; i++) {
            dst[offset + i] = sector[i];
        }
    }
    if (out_size != NULL) {
        *out_size = sb.data_bytes;
    }
    return true;
}
