#include <oxpid/ata.h>
#include <oxpid/io.h>

#define ATA_DATA       0x1F0
#define ATA_SECCOUNT   0x1F2
#define ATA_LBA_LOW    0x1F3
#define ATA_LBA_MID    0x1F4
#define ATA_LBA_HIGH   0x1F5
#define ATA_DRIVE_HEAD 0x1F6
#define ATA_STATUS     0x1F7
#define ATA_COMMAND    0x1F7

#define ATA_SR_BSY     0x80
#define ATA_SR_DRQ     0x08
#define ATA_SR_ERR     0x01

#define ATA_CMD_READ   0x20
#define ATA_CMD_WRITE  0x30
#define ATA_CMD_FLUSH  0xE7

static bool ata_wait_bsy(void) {
    uint32_t timeout = 500000u;
    while ((inb(ATA_STATUS) & ATA_SR_BSY) && timeout--) {
    }
    return timeout > 0;
}

static bool ata_wait_drq(void) {
    uint32_t timeout = 500000u;
    while (timeout--) {
        uint8_t st = inb(ATA_STATUS);
        if (st == 0xFF || (st & ATA_SR_ERR)) {
            return false;
        }
        if (st & ATA_SR_DRQ) {
            return true;
        }
    }
    return false;
}

static void ata_issue(uint32_t lba, uint8_t cmd) {
    outb(ATA_DRIVE_HEAD, (uint8_t)(0xE0u | ((lba >> 24) & 0x0Fu)));
    outb(ATA_SECCOUNT, 1);
    outb(ATA_LBA_LOW,  (uint8_t)(lba & 0xFFu));
    outb(ATA_LBA_MID,  (uint8_t)((lba >> 8) & 0xFFu));
    outb(ATA_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFFu));
    outb(ATA_COMMAND,  cmd);
}

bool ata_read_sector(uint32_t lba, uint8_t *buf512) {
    if (!ata_wait_bsy()) {
        return false;
    }
    ata_issue(lba, ATA_CMD_READ);
    if (!ata_wait_drq()) {
        return false;
    }
    for (int i = 0; i < 256; i++) {
        uint16_t w = inw(ATA_DATA);
        buf512[i * 2]     = (uint8_t)(w & 0xFFu);
        buf512[i * 2 + 1] = (uint8_t)((w >> 8) & 0xFFu);
    }
    return true;
}

bool ata_write_sector(uint32_t lba, const uint8_t *buf512) {
    if (!ata_wait_bsy()) {
        return false;
    }
    ata_issue(lba, ATA_CMD_WRITE);
    if (!ata_wait_drq()) {
        return false;
    }
    for (int i = 0; i < 256; i++) {
        uint16_t w = (uint16_t)buf512[i * 2] | ((uint16_t)buf512[i * 2 + 1] << 8);
        outw(ATA_DATA, w);
    }
    outb(ATA_COMMAND, ATA_CMD_FLUSH);
    return ata_wait_bsy();
}
