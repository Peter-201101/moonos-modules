#ifndef PS2_H
#define PS2_H

#include <types.h>
#include <module.h>

/* PS/2 ports */
#define PS2_DATA    0x60
#define PS2_STATUS  0x64
#define PS2_CMD     0x64

/* Special keys */
#define KEY_UNKNOWN  0x00
#define KEY_ESC      0x01
#define KEY_ENTER    0x1C
#define KEY_SPACE    0x39
#define KEY_BKSP     0x0E
#define KEY_TAB      0x0F
#define KEY_LSHIFT   0x2A
#define KEY_RSHIFT   0x36
#define KEY_LCTRL    0x1D
#define KEY_LALT     0x38
#define KEY_CAPS     0x3A
#define KEY_F1       0x3B
#define KEY_F12      0x58

typedef struct {
    uint8_t  scancode;
    char     ascii;
    bool     pressed;   /* true = keydown, false = keyup */
    bool     shift;
    bool     ctrl;
    bool     alt;
} key_event_t;

typedef void (*key_callback_t)(key_event_t *event);

void ps2_init(void);
void ps2_register_callback(key_callback_t cb);
char ps2_getchar(void);         /* blocking */
bool ps2_has_input(void);

extern module_t keyboard_module;

#endif