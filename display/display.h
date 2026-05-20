#ifndef DISPLAY_H
#define DISPLAY_H

#include <types.h>

typedef enum {
    COLOR_BLACK = 0, COLOR_BLUE, COLOR_GREEN, COLOR_CYAN,
    COLOR_RED, COLOR_MAGENTA, COLOR_BROWN, COLOR_LIGHT_GREY,
    COLOR_DARK_GREY, COLOR_LIGHT_BLUE, COLOR_LIGHT_GREEN, COLOR_LIGHT_CYAN,
    COLOR_LIGHT_RED, COLOR_LIGHT_MAGENTA, COLOR_YELLOW, COLOR_WHITE,
} color_t;

/* Abstract display interface */
typedef struct {
    void (*init)(void);
    void (*clear)(void);
    void (*putchar)(char c);
    void (*puts)(const char *s);
    void (*set_color)(color_t fg, color_t bg);
    void (*set_cursor)(uint32_t x, uint32_t y);
    void (*get_cursor)(uint32_t *x, uint32_t *y);
} display_ops_t;

void display_register(display_ops_t *ops);
void display_putchar(char c);
void display_puts(const char *s);
void display_set_color(color_t fg, color_t bg);
void display_clear(void);
void display_printf(const char *fmt, ...);

#endif