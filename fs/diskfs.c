#include <oxpid/diskfs.h>
#include <oxpid/ata.h>
#include <oxpid/string.h>

#define SECTOR_SIZE    512u
#define SUPERBLOCK_LBA 1u
#define DATA_START_LBA 2u
#define MAX_SLOTS      4u

struct slot_entry {
    uint32_t start_lba;
    uint32_t sector_count;
    uint32_t byte_len;
    uint32_t used;
};

struct oxpidfs_sb {
    uint32_t magic;
    uint32_t version;
    struct slot_entry slots[MAX_SLOTS];
};

/* Slot 0: VFS user files, Slot 1: SMB inventory & billing ledger */
extern uint32_t vfs_export_snapshot(uint8_t *buf, uint32_t max_len);
extern bool     vfs_import_snapshot(const uint8_t *buf, uint32_t len);
extern uint32_t biz_export_snapshot(uint8_t *buf, uint32_t max_len);
extern bool     biz_import_snapshot(const uint8_t *buf, uint32_t len);

/* Reserve fixed LBA windows per slot so saves never overlap */
#define SLOT_SECTORS 64u /* 32 KiB per slot */

static bool read_sb(struct oxpidfs_sb *sb) {
    uint8_t sec[SECTOR_SIZE];
    if (!ata_read_sector(SUPERBLOCK_LBA, sec)) {
        return false;
    }
    memcpy(sb, sec, sizeof(*sb));
    return sb->magic == OXPIDFS_MAGIC;
}

static bool write_sb(const struct oxpidfs_sb *sb) {
    uint8_t sec[SECTOR_SIZE];
    memset(sec, 0, sizeof(sec));
    memcpy(sec, sb, sizeof(*sb));
    return ata_write_sector(SUPERBLOCK_LBA, sec);
}

bool diskfs_save_blob(uint32_t slot, const void *data, uint32_t len) {
    struct oxpidfs_sb sb;
    uint8_t sec[SECTOR_SIZE];
    uint32_t sectors;
    uint32_t start_lba;
    const uint8_t *src = (const uint8_t *)data;

    if (slot >= MAX_SLOTS) {
        return false;
    }
    sectors = (len + SECTOR_SIZE - 1u) / SECTOR_SIZE;
    if (sectors > SLOT_SECTORS) {
        return false;
    }

    if (!read_sb(&sb)) {
        memset(&sb, 0, sizeof(sb));
        sb.magic = OXPIDFS_MAGIC;
        sb.version = 1;
    }

    start_lba = DATA_START_LBA + (slot * SLOT_SECTORS);
    for (uint32_t s = 0; s < sectors; s++) {
        uint32_t off = s * SECTOR_SIZE;
        uint32_t chunk = (len - off > SECTOR_SIZE) ? SECTOR_SIZE : (len - off);
        memset(sec, 0, sizeof(sec));
        memcpy(sec, src + off, chunk);
        if (!ata_write_sector(start_lba + s, sec)) {
            return false;
        }
    }

    sb.slots[slot].start_lba = start_lba;
    sb.slots[slot].sector_count = sectors;
    sb.slots[slot].byte_len = len;
    sb.slots[slot].used = 1;
    return write_sb(&sb);
}

bool diskfs_load_blob(uint32_t slot, void *out, uint32_t max_len, uint32_t *out_len) {
    struct oxpidfs_sb sb;
    uint8_t sec[SECTOR_SIZE];
    uint8_t *dst = (uint8_t *)out;

    if (slot >= MAX_SLOTS || !read_sb(&sb)) {
        return false;
    }
    if (!sb.slots[slot].used || sb.slots[slot].byte_len > max_len) {
        return false;
    }

    uint32_t len = sb.slots[slot].byte_len;
    for (uint32_t s = 0; s < sb.slots[slot].sector_count; s++) {
        uint32_t off = s * SECTOR_SIZE;
        uint32_t chunk = (len - off > SECTOR_SIZE) ? SECTOR_SIZE : (len - off);
        if (!ata_read_sector(sb.slots[slot].start_lba + s, sec)) {
            return false;
        }
        memcpy(dst + off, sec, chunk);
    }
    if (out_len != NULL) {
        *out_len = len;
    }
    return true;
}

static uint8_t g_io_buf[16384];

bool diskfs_sync_all(void) {
    uint32_t n = biz_export_snapshot(g_io_buf, sizeof(g_io_buf));
    if (n > 0 && !diskfs_save_blob(1, g_io_buf, n)) {
        return false;
    }
    return true;
}

bool diskfs_load_all(void) {
    uint32_t n = 0;
    if (diskfs_load_blob(1, g_io_buf, sizeof(g_io_buf), &n)) {
        return biz_import_snapshot(g_io_buf, n);
    }
    return false;
}
