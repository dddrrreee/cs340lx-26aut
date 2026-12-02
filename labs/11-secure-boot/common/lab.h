#ifndef SECURE_BOOT_LAB_H
#define SECURE_BOOT_LAB_H

#include "keys.h"

#include <stddef.h>
#include <stdint.h>

enum boot_file {
    BOOTCODE_FILE,
    CONFIG_FILE,
    START_FILE,
    FIXUP_FILE,
    KERNEL_FILE,
    BOOT_FILE_COUNT,
};

enum {
    BOOT_TAG_COUNT = 3,
    HMAC_SHA1_BYTES = 20,
    PATH_BUFFER_BYTES = 4096,
};

struct file_bytes {
    uint8_t *data;
    size_t size;
};

extern const char *const boot_file_names[BOOT_FILE_COUNT];
extern const char *const boot_tag_names[BOOT_TAG_COUNT];
extern const char expected_config_txt[];

void fail(const char *message) __attribute__((noreturn));
void random_bytes(void *buffer, size_t size);
struct file_bytes read_file(const char *path);
void write_new_file(const char *path, const void *data, size_t size,
                    unsigned mode);
void make_path(char path[PATH_BUFFER_BYTES], const char *directory,
               const char *name);
int firmware_hash_matches(enum boot_file file, int patched, const void *data,
                          size_t size);

/* Implemented in code/check2/patch-start.c. */
int patch_start_firmware(uint8_t *data, size_t size);

/* Implemented in code/check3/sign.c. */
int make_boot_tags(const uint8_t rom_key[KEY_BYTES],
                   const uint8_t firmware_key[KEY_BYTES],
                   const struct file_bytes files[BOOT_FILE_COUNT],
                   uint8_t tags[BOOT_TAG_COUNT][HMAC_SHA1_BYTES]);

#endif
