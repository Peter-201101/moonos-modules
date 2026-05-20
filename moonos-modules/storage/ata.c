#include "ata.h"
#include <hal/x86/serial/serial_debug.h>

#ifdef ARCH_X86
static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t val;
    __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline uint16_t inw(uint16_t port)
{
    uint16_t val;
    __asm__ volatile("inw %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outw(uint16_t port, uint16_t val)
{
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline void io_wait(void)
{
    inb(0x80);
}

/*---------------------------------------------------------------------------
 * Drive table
 *---------------------------------------------------------------------------*/

static ata_drive_t drives[ATA_MAX_DRIVES] = {
    { false, false, ATA_PRIMARY_BASE,   ATA_PRIMARY_CTRL   }, /* 0: pri master */
    { false, true,  ATA_PRIMARY_BASE,   ATA_PRIMARY_CTRL   }, /* 1: pri slave  */
    { false, false, ATA_SECONDARY_BASE, ATA_SECONDARY_CTRL }, /* 2: sec master */
    { false, true,  ATA_SECONDARY_BASE, ATA_SECONDARY_CTRL }, /* 3: sec slave  */
};

/*---------------------------------------------------------------------------
 * Internal helpers
 *---------------------------------------------------------------------------*/

static void ata_delay(uint16_t ctrl)
{
    /* 400ns delay — baca status register 4x */
    inb(ctrl);
    inb(ctrl);
    inb(ctrl);
    inb(ctrl);
}

static int ata_wait_ready(uint16_t base, uint16_t ctrl)
{
    uint32_t timeout = 100000;
    uint8_t  status;

    /* Tunggu BSY clear */
    while (timeout--) {
        status = inb(ctrl);
        if (!(status & ATA_SR_BSY)) break;
        io_wait();
    }

    if (timeout == 0) {
        serial_puts("[ATA] Timeout waiting BSY\n");
        return -1;
    }

    /* Tunggu DRDY set */
    timeout = 100000;
    while (timeout--) {
        status = inb(base + ATA_REG_STATUS);
        if (status & ATA_SR_ERR) {
            serial_printf("[ATA] Error bit set: %x\n", inb(base + ATA_REG_ERROR));
            return -1;
        }
        if (status & ATA_SR_DRDY) break;
        io_wait();
    }

    return (timeout == 0) ? -1 : 0;
}

static int ata_wait_drq(uint16_t base)
{
    uint32_t timeout = 100000;
    uint8_t  status;

    while (timeout--) {
        status = inb(base + ATA_REG_STATUS);
        if (status & ATA_SR_ERR)  return -1;
        if (status & ATA_SR_DRQ)  return 0;
        io_wait();
    }

    serial_puts("[ATA] Timeout waiting DRQ\n");
    return -1;
}

/*---------------------------------------------------------------------------
 * IDENTIFY — detect drive
 *---------------------------------------------------------------------------*/

static bool ata_identify(uint8_t drive_idx)
{
    ata_drive_t *drv  = &drives[drive_idx];
    uint16_t     base = drv->base;
    uint16_t     ctrl = drv->ctrl;

    /* Select drive */
    outb(base + ATA_REG_DRIVE,
         drv->is_slave ? ATA_DRIVE_SLAVE : ATA_DRIVE_MASTER);
    ata_delay(ctrl);

    /* Zero LBA dan sector count */
    outb(base + ATA_REG_SECCOUNT, 0);
    outb(base + ATA_REG_LBA_LO,  0);
    outb(base + ATA_REG_LBA_MID, 0);
    outb(base + ATA_REG_LBA_HI,  0);

    /* Send IDENTIFY */
    outb(base + ATA_REG_CMD, ATA_CMD_IDENTIFY);
    ata_delay(ctrl);

    /* Cek apakah drive ada */
    if (inb(base + ATA_REG_STATUS) == 0) return false;

    /* Tunggu BSY clear */
    uint32_t timeout = 100000;
    while (inb(base + ATA_REG_STATUS) & ATA_SR_BSY) {
        if (--timeout == 0) return false;
        io_wait();
    }

    /* Cek apakah ATAPI (bukan ATA) */
    if (inb(base + ATA_REG_LBA_MID) != 0 ||
        inb(base + ATA_REG_LBA_HI)  != 0) {
        serial_printf("[ATA] Drive %u is ATAPI, skipping\n", drive_idx);
        return false;
    }

    /* Tunggu DRQ */
    if (ata_wait_drq(base) < 0) return false;

    /* Baca 256 words IDENTIFY data */
    uint16_t identify[256];
    for (int i = 0; i < 256; i++)
        identify[i] = inw(base + ATA_REG_DATA);

    /* Parse model string (words 27-46, big-endian per word) */
    for (int i = 0; i < 20; i++) {
        drv->model[i*2]     = (char)(identify[27 + i] >> 8);
        drv->model[i*2 + 1] = (char)(identify[27 + i] & 0xFF);
    }
    drv->model[40] = '\0';

    /* Trim trailing spaces */
    for (int i = 39; i >= 0 && drv->model[i] == ' '; i--)
        drv->model[i] = '\0';

    /* Total sectors (LBA28: words 60-61) */
    drv->sectors = ((uint32_t)identify[61] << 16) | identify[60];
    drv->present = true;

    return true;
}

/*---------------------------------------------------------------------------
 * LBA setup helper
 *---------------------------------------------------------------------------*/

static void ata_setup_lba(ata_drive_t *drv, uint32_t lba, uint8_t n)
{
    uint16_t base = drv->base;

    outb(base + ATA_REG_DRIVE,
         (drv->is_slave ? ATA_DRIVE_SLAVE : ATA_DRIVE_MASTER)
         | ATA_LBA_MODE
         | ((lba >> 24) & 0x0F));

    outb(base + ATA_REG_SECCOUNT, n);
    outb(base + ATA_REG_LBA_LO,   (uint8_t)(lba & 0xFF));
    outb(base + ATA_REG_LBA_MID,  (uint8_t)((lba >> 8)  & 0xFF));
    outb(base + ATA_REG_LBA_HI,   (uint8_t)((lba >> 16) & 0xFF));
}

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

void ata_init(void)
{
    serial_puts("[ATA] Detecting drives...\n");

    for (uint8_t i = 0; i < ATA_MAX_DRIVES; i++) {
        if (ata_identify(i)) {
            serial_printf("[ATA] Drive %u: %s (%u MB)\n",
                i,
                drives[i].model,
                (drives[i].sectors / 2) / 1024);
        } else {
            serial_printf("[ATA] Drive %u: not present\n", i);
        }
    }
}

int ata_read(uint8_t drive_idx, uint32_t lba, uint8_t n, uint16_t *buf)
{
    if (drive_idx >= ATA_MAX_DRIVES) return -1;
    ata_drive_t *drv = &drives[drive_idx];
    if (!drv->present) return -1;
    if (n == 0) return 0;

    uint16_t base = drv->base;
    uint16_t ctrl = drv->ctrl;

    /* Wait drive ready */
    if (ata_wait_ready(base, ctrl) < 0) return -1;

    /* Setup LBA */
    ata_setup_lba(drv, lba, n);

    /* Send READ command */
    outb(base + ATA_REG_CMD, ATA_CMD_READ_PIO);
    ata_delay(ctrl);

    /* Baca setiap sector */
    for (uint8_t s = 0; s < n; s++) {
        if (ata_wait_drq(base) < 0) return -1;

        for (int i = 0; i < 256; i++)
            buf[s * 256 + i] = inw(base + ATA_REG_DATA);

        ata_delay(ctrl);
    }

    return 0;
}

int ata_write(uint8_t drive_idx, uint32_t lba, uint8_t n, uint16_t *buf)
{
    if (drive_idx >= ATA_MAX_DRIVES) return -1;
    ata_drive_t *drv = &drives[drive_idx];
    if (!drv->present) return -1;
    if (n == 0) return 0;

    uint16_t base = drv->base;
    uint16_t ctrl = drv->ctrl;

    if (ata_wait_ready(base, ctrl) < 0) return -1;

    ata_setup_lba(drv, lba, n);

    outb(base + ATA_REG_CMD, ATA_CMD_WRITE_PIO);
    ata_delay(ctrl);

    for (uint8_t s = 0; s < n; s++) {
        if (ata_wait_drq(base) < 0) return -1;

        for (int i = 0; i < 256; i++)
            outw(base + ATA_REG_DATA, buf[s * 256 + i]);

        ata_delay(ctrl);
    }

    /* Flush cache */
    outb(base + ATA_REG_CMD, ATA_CMD_FLUSH);
    ata_wait_ready(base, ctrl);

    return 0;
}

ata_drive_t *ata_get_drive(uint8_t drive)
{
    if (drive >= ATA_MAX_DRIVES) return NULL;
    return drives[drive].present ? &drives[drive] : NULL;
}

void ata_dump(void)
{
    serial_puts("[ATA] === Drive list ===\n");
    for (uint8_t i = 0; i < ATA_MAX_DRIVES; i++) {
        if (drives[i].present) {
            serial_printf("[ATA] [%u] %s | %u sectors | %u MB\n",
                i,
                drives[i].model,
                drives[i].sectors,
                (drives[i].sectors / 2) / 1024);
        }
    }
    serial_puts("[ATA] =================\n");
}

/*---------------------------------------------------------------------------
 * Module lifecycle
 *---------------------------------------------------------------------------*/

static int ata_module_init(void)
{
    ata_init();
    return MODULE_OK;
}

static int ata_module_exit(void)
{
    return MODULE_OK;
}
#endif /* ARCH_X86 */

#ifdef ARCH_ARM
/* ARM storage — belum diimplementasikan, nanti pakai eMMC/SD */
static int ata_module_init(void) { return MODULE_OK; }
static int ata_module_exit(void) { return MODULE_OK; }

void     ata_init(void) {}
int      ata_read(uint8_t d, uint32_t l, uint8_t n, uint16_t *b)
         { (void)d;(void)l;(void)n;(void)b; return -1; }
int      ata_write(uint8_t d, uint32_t l, uint8_t n, uint16_t *b)
         { (void)d;(void)l;(void)n;(void)b; return -1; }
ata_drive_t *ata_get_drive(uint8_t drive) { (void)drive; return NULL; }
void     ata_dump(void) {}
#endif /* ARCH_ARM */

module_t ata_module = {
    .name    = "ata",
    .version = "1.0",
    .state   = MODULE_UNLOADED,
    .init    = ata_module_init,
    .exit    = ata_module_exit,
    .next    = NULL,
};