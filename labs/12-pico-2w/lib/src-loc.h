typedef struct {
    const char *file;
    const char *func;
    unsigned lineno;
} src_loc_t;

static inline src_loc_t src_loc_mk(const char *file, const char *func, unsigned lineno) {
    return (src_loc_t) {.file = file, .func = func, .lineno = lineno};
}

#define SRC_LOC_MK() src_loc_mk(__FILE__, __FUNCTION__, __LINE__)

#define loc_panic(l, args...) do {                                  \
    printk("LOC_PANIC: %s:%s:%d", (l).file, (l).func, (l).lineno);  \
    printk(args);                                                   \
    pico2_reboot_immediate();                                       \
} while(0)

#define loc_panic_fn(l, args...) do {                                           \
    printk("LOC_PANIC: %s:%s:%d: called from=%s:%s:%d", __FILE__, __FUNCTION__, \
            __LINE__, (l).file, (l).func, (l).lineno);                          \
    printk(args);                                                               \
    pico2_reboot_immediate();                                                   \
} while(0)

#define loc_debug(l, args...) do {                                  \
    printk("LOC_PANIC: %s:%s:%d", (l).file, (l).func, (l).lineno);  \
    printk(args);                                                   \
} while(0)
