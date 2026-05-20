#include "ps2.h"
#include <module.h>

#ifdef ARCH_X86
#include <hal/x86/interrupt/irq.h>

static inline uint8_t inb(uint16_t port)
{
    uint8_t val;
    __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

/* US QWERTY scancode → ASCII */
static const char scancode_map[] = {
    0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    '-', '=', '\b','\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i',
    'o', 'p', '[', ']', '\n', 0,  'a', 's', 'd', 'f', 'g', 'h',
    'j', 'k', 'l', ';', '\'','`', 0,  '\\','z', 'x', 'c', 'v',
    'b', 'n', 'm', ',', '.', '/', 0,   '*', 0,  ' ',
};

static const char scancode_map_shift[] = {
    0,   27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')',
    '_', '+', '\b','\t','Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
    'O', 'P', '{', '}', '\n', 0,  'A', 'S', 'D', 'F', 'G', 'H',
    'J', 'K', 'L', ':', '"', '~', 0,  '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M', '<', '>', '?', 0,   '*', 0,  ' ',
};

/* Circular key buffer */
#define KEY_BUF_SIZE 64
static char     key_buf[KEY_BUF_SIZE];
static uint32_t key_buf_head = 0;
static uint32_t key_buf_tail = 0;

static bool shift_pressed = false;
static bool ctrl_pressed  = false;
static bool alt_pressed   = false;

static key_callback_t user_callback = NULL;

static void key_buf_push(char c)
{
    uint32_t next = (key_buf_head + 1) % KEY_BUF_SIZE;
    if (next != key_buf_tail) {
        key_buf[key_buf_head] = c;
        key_buf_head = next;
    }
}

static char key_buf_pop(void)
{
    if (key_buf_head == key_buf_tail) return 0;
    char c = key_buf[key_buf_tail];
    key_buf_tail = (key_buf_tail + 1) % KEY_BUF_SIZE;
    return c;
}

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" :: "a"(val), "Nd"(port));
}

static void ps2_irq_handler(registers_t *regs)
{
    (void)regs;
    uint8_t scancode = inb(PS2_DATA);
    bool    released = (scancode & 0x80) != 0;
    uint8_t code     = scancode & 0x7F;

    /* Track modifier keys */
    if (code == KEY_LSHIFT || code == KEY_RSHIFT) {
        shift_pressed = !released; return;
    }
    if (code == KEY_LCTRL) { ctrl_pressed = !released; return; }
    if (code == KEY_LALT)  { alt_pressed  = !released; return; }

    if (released) return;

    /* Translate scancode */
    char ascii = 0;
    if (code < sizeof(scancode_map)) {
        ascii = shift_pressed
            ? (code < sizeof(scancode_map_shift) ? scancode_map_shift[code] : 0)
            : scancode_map[code];
    }

    /* Fire callback */
    if (user_callback) {
        key_event_t ev = {
            .scancode = code,
            .ascii    = ascii,
            .pressed  = !released,
            .shift    = shift_pressed,
            .ctrl     = ctrl_pressed,
            .alt      = alt_pressed,
        };
        user_callback(&ev);
    }

    /* Buffer untuk ps2_getchar() */
    if (ascii) key_buf_push(ascii);
}

void ps2_init(void)
{
    // 1. Aktifkan port pertama PS/2 (keyboard)
    // Kirim perintah 0xAE ke port kontrol (0x64)
    // Tunggu sampai input buffer controller kosong
    while (inb(0x64) & 0x02);
    outb(0x64, 0xAE);   // Enable first PS/2 port

    // 2. Baca konfigurasi controller saat ini
    while (inb(0x64) & 0x02);
    outb(0x64, 0x20);
    while (!(inb(0x64) & 0x01));
    uint8_t config = inb(0x60);

    // 3. Set bit 0 (enable interrupt for first port) dan bit 4 (enable keyboard clock)
    config |= 0x01;
    // Jika perlu, set bit 4 juga: config |= 0x10;  (tapi biasanya sudah)

    // 4. Tulis kembali konfigurasi
    while (inb(0x64) & 0x02);
    outb(0x64, 0x60);
    while (inb(0x64) & 0x02);
    outb(0x60, config);

    // 5. Daftarkan handler IRQ
    irq_register(1, ps2_irq_handler);
}

void ps2_register_callback(key_callback_t cb)
{
    user_callback = cb;
}

bool ps2_has_input(void)
{
    return key_buf_head != key_buf_tail;
}

char ps2_getchar(void)
{
    while (!ps2_has_input())
        __asm__ volatile("hlt");
    return key_buf_pop();
}

static int keyboard_module_init(void)
{
    ps2_init();
    return MODULE_OK;
}

static int keyboard_module_exit(void)
{
    irq_unregister(1);
    return MODULE_OK;
}
#endif /* ARCH_X86 */

#ifdef ARCH_ARM
static int keyboard_module_init(void) { return MODULE_OK; }
static int keyboard_module_exit(void) { return MODULE_OK; }

void ps2_init(void) {}
void ps2_register_callback(key_callback_t cb) { (void)cb; }
bool ps2_has_input(void) { return false; }
char ps2_getchar(void) { return 0; }
#endif /* ARCH_ARM */

module_t keyboard_module = {
    .name    = "keyboard",
    .version = "1.0",
    .state   = MODULE_UNLOADED,
    .init    = keyboard_module_init,
    .exit    = keyboard_module_exit,
    .next    = NULL,
};