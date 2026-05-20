#include "serial.h"
#include <module.h>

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

static serial_port_t ports[4] = {
    { SERIAL_COM1, SERIAL_BAUD_38400, false },
    { SERIAL_COM2, SERIAL_BAUD_38400, false },
    { SERIAL_COM3, SERIAL_BAUD_38400, false },
    { SERIAL_COM4, SERIAL_BAUD_38400, false },
};

int serial_port_init(uint16_t port, uint32_t baud)
{
    outb(port + 1, 0x00);
    outb(port + 3, 0x80);
    outb(port + 0, (uint8_t)(baud & 0xFF));
    outb(port + 1, (uint8_t)((baud >> 8) & 0xFF));
    outb(port + 3, 0x03);
    outb(port + 2, 0xC7);
    outb(port + 4, 0x0B);

    outb(port + 4, 0x1E);
    outb(port + 0, 0xAE);
    if (inb(port + 0) != 0xAE) return MODULE_ERR;
    outb(port + 4, 0x0F);

    for (int i = 0; i < 4; i++) {
        if (ports[i].port == port) {
            ports[i].ready        = true;
            ports[i].baud_divisor = baud;
            break;
        }
    }
    return MODULE_OK;
}

static bool tx_empty(uint16_t port) { return (inb(port + 5) & 0x20) != 0; }
bool serial_port_has_data(uint16_t port) { return (inb(port + 5) & 0x01) != 0; }

void serial_port_putchar(uint16_t port, char c)
{
    while (!tx_empty(port));
    outb(port, (uint8_t)c);
}

void serial_port_puts(uint16_t port, const char *s)
{
    while (*s) serial_port_putchar(port, *s++);
}

char serial_port_getchar(uint16_t port)
{
    while (!serial_port_has_data(port));
    return (char)inb(port);
}

char serial_getchar(void)
{
    while (!(inb(SERIAL_COM1 + 5) & 1));
    return inb(SERIAL_COM1);
}

int serial_getchar_nonblock(void)
{
    if (inb(SERIAL_COM1 + 5) & 1)
        return inb(SERIAL_COM1);
    else
        return -1;
}

static int serial_module_init(void)
{
    return serial_port_init(SERIAL_COM1, SERIAL_BAUD_38400);
}
#endif /* ARCH_X86 */

#ifdef ARCH_ARM
int serial_port_init(uint16_t port, uint32_t baud)
{
    (void)port; (void)baud;
    return MODULE_OK;
}

void serial_port_putchar(uint16_t port, char c)
{
    (void)port;
    extern void uart_putchar(char c);
    uart_putchar(c);
}

void serial_port_puts(uint16_t port, const char *s)
{
    (void)port;
    extern void uart_puts(const char *s);
    uart_puts(s);
}

char serial_port_getchar(uint16_t port)
{
    (void)port;
    return 0;
}

bool serial_port_has_data(uint16_t port)
{
    (void)port;
    return false;
}

static int serial_module_init(void) { return MODULE_OK; }
#endif /* ARCH_ARM */

static int serial_module_exit(void) { return MODULE_OK; }

module_t serial_module = {
    .name    = "serial",
    .version = "1.0",
    .state   = MODULE_UNLOADED,
    .init    = serial_module_init,
    .exit    = serial_module_exit,
    .next    = NULL,
};