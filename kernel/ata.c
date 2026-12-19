#include "ata.h"
#include "ports.h"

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
    uint32_t timeout = 1000000;
    while ((inb(ATA_STATUS) & ATA_SR_BSY) && timeout--) {
    }
    return timeout > 0;
}

static bool ata_wait_drq(void) {
    uint32_t timeout = 1000000;
    uint8_t status;
    while (timeout--) {
        status = inb(ATA_STATUS);
        if (status & ATA_SR_ERR) {
            return false;
        }
        if (status & ATA_SR_DRQ) {
            return true;
        }
    }
    return false;
}

static void ata_select_lba(uint32_t lba, uint8_t cmd) {
    outb(ATA_DRIVE_HEAD, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F)));
    outb(ATA_SECCOUNT, 1);
    outb(ATA_LBA_LOW,  (uint8_t)(lba & 0xFF));
    outb(ATA_LBA_MID,  (uint8_t)((lba >> 8) & 0xFF));
    outb(ATA_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_COMMAND,  cmd);
}

bool ata_read_sector(uint32_t lba, uint8_t *buf512) {
    int i;
    if (!ata_wait_bsy()) {
        return false;
    }
    ata_select_lba(lba, ATA_CMD_READ);
    if (!ata_wait_drq()) {
        return false;
    }
    for (i = 0; i < 256; i++) {
        uint16_t word = inw(ATA_DATA);
        buf512[i * 2]     = (uint8_t)(word & 0xFF);
        buf512[i * 2 + 1] = (uint8_t)((word >> 8) & 0xFF);
    }
    return true;
}

bool ata_write_sector(uint32_t lba, const uint8_t *buf512) {
    int i;
    if (!ata_wait_bsy()) {
        return false;
    }
    ata_select_lba(lba, ATA_CMD_WRITE);
    if (!ata_wait_drq()) {
        return false;
    }
    for (i = 0; i < 256; i++) {
        uint16_t word = (uint16_t)buf512[i * 2] | ((uint16_t)buf512[i * 2 + 1] << 8);
        outw(ATA_DATA, word);
    }
    outb(ATA_COMMAND, ATA_CMD_FLUSH);
    return ata_wait_bsy();
}
