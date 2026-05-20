#ifndef MODULE_H
#define MODULE_H

#include <types.h>

/* Module states */
typedef enum {
    MODULE_UNLOADED = 0,
    MODULE_LOADING,
    MODULE_READY,
    MODULE_ERROR,
} module_state_t;

/* Module descriptor — setiap module harus punya ini */
typedef struct module {
    const char    *name;
    const char    *version;
    module_state_t state;

    /* Lifecycle */
    int (*init)(void);      /* dipanggil waktu module di-load */
    int (*exit)(void);      /* dipanggil waktu module di-unload */

    struct module *next;
} module_t;

/* Return codes */
#define MODULE_OK    0
#define MODULE_ERR  -1

/* Macro untuk deklarasi module */
#define MODULE_DECLARE(mod) \
    module_t *__module_##mod = &mod

#endif