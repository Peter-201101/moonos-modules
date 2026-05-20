#include "display.h"
#include <stdarg.h>
#include <types.h>

static display_ops_t *active_display = NULL;

void display_register(display_ops_t *ops)
{
    active_display = ops;
    if (ops && ops->init)
        ops->init();
}

void display_putchar(char c)
{
    if (active_display && active_display->putchar)
        active_display->putchar(c);
}

void display_puts(const char *s)
{
    if (active_display && active_display->puts)
        active_display->puts(s);
}

void display_set_color(color_t fg, color_t bg)
{
    if (active_display && active_display->set_color)
        active_display->set_color(fg, bg);
}

void display_clear(void)
{
    if (active_display && active_display->clear)
        active_display->clear();
}

static void print_uint(uint32_t n, uint32_t base)
{
    static const char digits[] = "0123456789ABCDEF";
    char buf[32]; int i = 0;
    if (!n) { display_putchar('0'); return; }
    while (n) { buf[i++] = digits[n % base]; n /= base; }
    while (i--) display_putchar(buf[i]);
}

void display_printf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    while (*fmt) {
        if (*fmt != '%') { display_putchar(*fmt++); continue; }
        fmt++;
        switch (*fmt++) {
            case 'd': {
                int32_t v = va_arg(args, int32_t);
                if (v < 0) { display_putchar('-'); v = -v; }
                print_uint((uint32_t)v, 10);
                break;
            }
            case 'u': print_uint(va_arg(args, uint32_t), 10); break;
            case 'x':
                display_puts("0x");
                print_uint(va_arg(args, uint32_t), 16);
                break;
            case 's': display_puts(va_arg(args, const char *)); break;
            case 'c': display_putchar((char)va_arg(args, int)); break;
            case '%': display_putchar('%'); break;
            default:  display_putchar('?'); break;
        }
    }

    va_end(args);
}