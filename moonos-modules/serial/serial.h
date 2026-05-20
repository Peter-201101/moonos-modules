#ifndef SERIAL_H
#define SERIAL_H

#include <types.h>
#include <module.h>

#define SERIAL_COM1 0x3F8
#define SERIAL_COM2 0x2F8
#define SERIAL_COM3 0x3E8
#define SERIAL_COM4 0x2E8

#define SERIAL_BAUD_38400  3
#define SERIAL_BAUD_19200  6
#define SERIAL_BAUD_9600   12
#define SERIAL_BAUD_115200 1

typedef struct {
    uint16_t port;
    uint32_t baud_divisor;
    bool     ready;
} serial_port_t;

int  serial_port_init(uint16_t port, uint32_t baud);
void serial_port_putchar(uint16_t port, char c);
void serial_port_puts(uint16_t port, const char *s);
char serial_port_getchar(uint16_t port);
char serial_getchar(void);
int serial_getchar_nonblock(void);
bool serial_port_has_data(uint16_t port);

extern module_t serial_module;

#endif