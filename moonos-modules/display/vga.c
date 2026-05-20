#include "display.h"
#include <module.h>
#include <stdarg.h>

#define VGA_WIDTH   80
#define VGA_HEIGHT  25
#define VGA_BUFFER  ((uint16_t *)0xB8000)

static uint16_t *vga_buf;
static uint8_t   vga_color;
static uint32_t  vga_col, vga_row;

/*---------------------------------------------------------------------------
 * Internal
 *---------------------------------------------------------------------------*/

#ifdef ARCH_X86

static inline uint8_t make_color(color_t fg, color_t bg)
{
    return (uint8_t)(fg | (bg << 4));
}

static inline uint16_t make_entry(char c, uint8_t color)
{
    return (uint16_t)c | ((uint16_t)color << 8);
}

static void vga_scroll(void)
{
    for (uint32_t r = 1; r < VGA_HEIGHT; r++)
        for (uint32_t c = 0; c < VGA_WIDTH; c++)
            vga_buf[(r-1) * VGA_WIDTH + c] = vga_buf[r * VGA_WIDTH + c];

    for (uint32_t c = 0; c < VGA_WIDTH; c++)
        vga_buf[(VGA_HEIGHT-1) * VGA_WIDTH + c] = make_entry(' ', vga_color);

    vga_row = VGA_HEIGHT - 1;
}

/*---------------------------------------------------------------------------
 * Display ops implementation
 *---------------------------------------------------------------------------*/

static void vga_op_init(void)
{
    vga_buf   = VGA_BUFFER;
    vga_color = make_color(COLOR_LIGHT_GREY, COLOR_BLACK);
    vga_col   = vga_row = 0;

    for (uint32_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga_buf[i] = make_entry(' ', vga_color);
}

static void vga_op_clear(void)
{
    for (uint32_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga_buf[i] = make_entry(' ', vga_color);
    vga_col = vga_row = 0;
}

static void vga_op_putchar(char c)
{
    if (c == '\n') {
        vga_col = 0;
        if (++vga_row >= VGA_HEIGHT) vga_scroll();
        return;
    }
    if (c == '\r') { vga_col = 0; return; }
    if (c == '\t') {
        vga_col = (vga_col + 8) & ~7u;
        if (vga_col >= VGA_WIDTH) {
            vga_col = 0;
            if (++vga_row >= VGA_HEIGHT) vga_scroll();
        }
        return;
    }

    vga_buf[vga_row * VGA_WIDTH + vga_col] = make_entry(c, vga_color);
    if (++vga_col >= VGA_WIDTH) {
        vga_col = 0;
        if (++vga_row >= VGA_HEIGHT) vga_scroll();
    }
}

static void vga_op_puts(const char *s)
{
    while (*s) vga_op_putchar(*s++);
}

static void vga_op_set_color(color_t fg, color_t bg)
{
    vga_color = make_color(fg, bg);
}

static void vga_op_set_cursor(uint32_t x, uint32_t y)
{
    if (x < VGA_WIDTH && y < VGA_HEIGHT) {
        vga_col = x;
        vga_row = y;
    }
}

static void vga_op_get_cursor(uint32_t *x, uint32_t *y)
{
    if (x) *x = vga_col;
    if (y) *y = vga_row;
}

static display_ops_t vga_ops = {
    .init       = vga_op_init,
    .clear      = vga_op_clear,
    .putchar    = vga_op_putchar,
    .puts       = vga_op_puts,
    .set_color  = vga_op_set_color,
    .set_cursor = vga_op_set_cursor,
    .get_cursor = vga_op_get_cursor,
};

/*---------------------------------------------------------------------------
 * Module lifecycle
 *---------------------------------------------------------------------------*/

static int vga_module_init(void)
{
    vga_op_init();
    display_register(&vga_ops);
    return MODULE_OK;
}

static int vga_module_exit(void)
{
    return MODULE_OK;
}

module_t vga_module = {
    .name    = "vga",
    .version = "1.0",
    .state   = MODULE_UNLOADED,
    .init    = vga_module_init,
    .exit    = vga_module_exit,
    .next    = NULL,
};
#endif

#ifdef ARCH_ARM
/* ARM tidak punya VGA — gunakan UART sebagai display */
static void arm_display_init(void)    {}
static void arm_display_clear(void)   {}
static void arm_display_putchar(char c)
{
    extern void uart_putchar(char c);
    uart_putchar(c);
}
static void arm_display_puts(const char *s)
{
    extern void uart_puts(const char *s);
    uart_puts(s);
}
static void arm_display_set_color(color_t fg, color_t bg) { (void)fg; (void)bg; }
static void arm_display_set_cursor(uint32_t x, uint32_t y) { (void)x; (void)y; }
static void arm_display_get_cursor(uint32_t *x, uint32_t *y)
{
    if (x) *x = 0;
    if (y) *y = 0;
}

static display_ops_t arm_display_ops = {
    .init       = arm_display_init,
    .clear      = arm_display_clear,
    .putchar    = arm_display_putchar,
    .puts       = arm_display_puts,
    .set_color  = arm_display_set_color,
    .set_cursor = arm_display_set_cursor,
    .get_cursor = arm_display_get_cursor,
};

static int vga_module_init(void)
{
    display_register(&arm_display_ops);
    return MODULE_OK;
}

static int vga_module_exit(void) { return MODULE_OK; }

module_t vga_module = {
    .name    = "vga",
    .version = "1.0",
    .state   = MODULE_UNLOADED,
    .init    = vga_module_init,
    .exit    = vga_module_exit,
    .next    = NULL,
};
#endif /* ARCH_ARM */