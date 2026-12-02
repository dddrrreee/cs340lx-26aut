#include "lab.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int is_boot_set_name(const char *name) {
    for (unsigned i = 0; i < BOOT_FILE_COUNT; i++)
        if (!strcmp(name, boot_file_names[i]))
            return 1;
    for (unsigned i = 0; i < BOOT_TAG_COUNT; i++)
        if (!strcmp(name, boot_tag_names[i]))
            return 1;
    return 0;
}

static void reject_extra_files(const char *directory) {
    DIR *stream = opendir(directory);
    if (!stream)
        fail("could not open boot-set directory");

    struct dirent *entry;
    while ((entry = readdir(stream))) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        if (!is_boot_set_name(entry->d_name))
            fail("boot-set directory contains an unexpected file");
    }

    if (closedir(stream))
        fail("could not close boot-set directory");
}

static void read_key(const char *directory, const char *name,
                     uint8_t key[KEY_BYTES]) {
    char path[PATH_BUFFER_BYTES];
    make_path(path, directory, name);

    struct stat status;
    if (stat(path, &status))
        fail("could not stat key file");
    if (status.st_mode & 077)
        fail("key files must be readable only by their owner (chmod 600)");

    struct file_bytes file = read_file(path);
    if (file.size != KEY_BYTES)
        fail("key file must contain exactly 16 raw bytes");

    unsigned any_bit = 0;
    for (unsigned i = 0; i < KEY_BYTES; i++)
        any_bit |= file.data[i];
    if (!any_bit)
        fail("key file is all zero");

    memcpy(key, file.data, KEY_BYTES);
    memset(file.data, 0, file.size);
    free(file.data);
}

static void read_boot_files(const char *directory,
                            struct file_bytes files[BOOT_FILE_COUNT]) {
    char path[PATH_BUFFER_BYTES];

    for (unsigned i = 0; i < BOOT_FILE_COUNT; i++) {
        make_path(path, directory, boot_file_names[i]);
        files[i] = read_file(path);
        if (!files[i].size)
            fail("boot-set directory contains an empty file");

        if ((i == BOOTCODE_FILE || i == START_FILE || i == FIXUP_FILE) &&
            !firmware_hash_matches((enum boot_file)i, 1, files[i].data,
                                   files[i].size))
            fail("boot set does not contain the expected firmware");
    }

    size_t config_size = strlen(expected_config_txt);
    if (files[CONFIG_FILE].size != config_size ||
        memcmp(files[CONFIG_FILE].data, expected_config_txt, config_size))
        fail("config.txt differs from boot/config.txt");
    if (files[KERNEL_FILE].size > 0x100000)
        fail("kernel.img is larger than one MiB");
}

static void ensure_tag_paths_are_new(const char *directory) {
    char path[PATH_BUFFER_BYTES];
    struct stat status;

    for (unsigned i = 0; i < BOOT_TAG_COUNT; i++) {
        make_path(path, directory, boot_tag_names[i]);
        if (!lstat(path, &status))
            fail("tag already exists; remove it explicitly before signing");
    }
}

static int tag_matches(const char *path,
                       const uint8_t expected[HMAC_SHA1_BYTES]) {
    struct file_bytes actual = read_file(path);
    unsigned difference = actual.size != HMAC_SHA1_BYTES;

    if (actual.size == HMAC_SHA1_BYTES)
        for (unsigned i = 0; i < HMAC_SHA1_BYTES; i++)
            difference |= actual.data[i] ^ expected[i];

    free(actual.data);
    return difference == 0;
}

int main(int argc, char **argv) {
    int checking = argc == 4 && !strcmp(argv[1], "--check");
    if ((!checking && argc != 3) || (argc == 4 && !checking))
        fail("usage: sign [--check] PLAN-DIRECTORY BOOT-SET-DIRECTORY");

    const char *plan_directory = argv[checking ? 2 : 1];
    const char *boot_directory = argv[checking ? 3 : 2];
    reject_extra_files(boot_directory);

    uint8_t rom_key[KEY_BYTES];
    uint8_t firmware_key[KEY_BYTES];
    read_key(plan_directory, "rom.key", rom_key);
    read_key(plan_directory, "firmware.key", firmware_key);

    struct file_bytes files[BOOT_FILE_COUNT];
    read_boot_files(boot_directory, files);

    uint8_t tags[BOOT_TAG_COUNT][HMAC_SHA1_BYTES];
    if (!make_boot_tags(rom_key, firmware_key, files, tags))
        fail("tags were not produced; finish code/check3/sign.c");

    char path[PATH_BUFFER_BYTES];
    if (!checking)
        ensure_tag_paths_are_new(boot_directory);

    for (unsigned i = 0; i < BOOT_TAG_COUNT; i++) {
        make_path(path, boot_directory, boot_tag_names[i]);
        if (!checking) {
            write_new_file(path, tags[i], HMAC_SHA1_BYTES, 0644);
        } else if (!tag_matches(path, tags[i])) {
            fprintf(stderr, "TAG MISMATCH: %s\n", boot_tag_names[i]);
            return 1;
        }
    }

    for (unsigned i = 0; i < BOOT_FILE_COUNT; i++)
        free(files[i].data);
    memset(rom_key, 0, sizeof rom_key);
    memset(firmware_key, 0, sizeof firmware_key);

    puts(checking ? "All three tags match."
                  : "Wrote bootsig.bin, 2ndsig.bin, and 3rdsig.bin.");
    return 0;
}
