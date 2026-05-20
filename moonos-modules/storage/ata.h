#ifndef ATA_H
#define ATA_H

#include <types.h>
#include <module.h>

/* ATA I/O ports — Primary bus */
#define ATA_PRIMARY_BASE    0x1F0
#define ATA_PRIMARY_CTRL    0x3F6

/* ATA I/O ports — Secondary bus */
#define ATA_SECONDARY_BASE  0x170
#define ATA_SECONDARY_CTRL  0x376

/* ATA registers (offset dari base) */
#define ATA_REG_DATA        0x00
#define ATA_REG_ERROR       0x01
#define ATA_REG_FEATURES    0x01
#define ATA_REG_SECCOUNT    0x02
#define ATA_REG_LBA_LO      0x03
#define ATA_REG_LBA_MID     0x04
#define ATA_REG_LBA_HI      0x05
#define ATA_REG_DRIVE       0x06
#define ATA_REG_STATUS      0x07
#define ATA_REG_CMD         0x07

/* ATA status bits */
#define ATA_SR_BSY          0x80    /* busy */
#define ATA_SR_DRDY         0x40    /* drive ready */
#define ATA_SR_DRQ          0x08    /* data request */
#define ATA_SR_ERR          0x01    /* error */

/* ATA commands */
#define ATA_CMD_READ_PIO    0x20
#define ATA_CMD_WRITE_PIO   0x30
#define ATA_CMD_IDENTIFY    0xEC
#define ATA_CMD_FLUSH       0xE7

/* Drive select */
#define ATA_DRIVE_MASTER    0xA0
#define ATA_DRIVE_SLAVE     0xB0
#define ATA_LBA_MODE        0x40

#define ATA_SECTOR_SIZE     512

/* Drive info */
typedef struct {
    bool     present;
    bool     is_slave;
    uint16_t base;
    uint16_t ctrl;
    uint32_t sectors;       /* total sectors */
    char     model[41];     /* model string dari IDENTIFY */
} ata_drive_t;

/* Max 4 drive: primary master/slave, secondary master/slave */
#define ATA_MAX_DRIVES 4

/* Init: detect semua drive */
void     ata_init(void);

/* Baca n sector dari LBA ke buffer */
int      ata_read(uint8_t drive, uint32_t lba, uint8_t n, uint16_t *buf);

/* Tulis n sector dari buffer ke LBA */
int      ata_write(uint8_t drive, uint32_t lba, uint8_t n, uint16_t *buf);

/* Ambil info drive */
ata_drive_t *ata_get_drive(uint8_t drive);

/* Print semua drive yang terdeteksi */
void ata_dump(void);

extern module_t ata_module;

#endif