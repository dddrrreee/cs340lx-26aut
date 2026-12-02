#include "lab.h"
#include "sha256.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

const char *const boot_file_names[BOOT_FILE_COUNT] = {
    "bootcode.bin",
    "config.txt",
    "start_cd.elf",
    "fixup_cd.dat",
    "kernel.img",
};

const char *const boot_tag_names[BOOT_TAG_COUNT] = {
    "bootsig.bin",
    "2ndsig.bin",
    "3rdsig.bin",
};

const char expected_config_txt[] =
    "arm_64bit=0\n"
    "start_file=start_cd.elf\n"
    "fixup_file=fixup_cd.dat\n"
    "kernel=kernel.img\n"
    "kernel_address=0x8000\n"
    "enable_uart=1\n"
    "core_freq=250\n"
    "gpu_mem=16\n"
    "device_tree=\n";

void fail(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

void random_bytes(void *buffer, size_t size) {
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd < 0)
        fail("cannot open /dev/urandom");

    uint8_t *next = buffer;
    while (size) {
        ssize_t received = read(fd, next, size);
        if (received < 0 && errno == EINTR)
            continue;
        if (received <= 0)
            fail("could not read random bytes");

        next += received;
        size -= (size_t)received;
    }

    if (close(fd))
        fail("could not close /dev/urandom");
}

struct file_bytes read_file(const char *path) {
    FILE *stream = fopen(path, "rb");
    if (!stream) {
        perror(path);
        exit(1);
    }
    if (fseek(stream, 0, SEEK_END))
        fail("could not seek input file");

    long length = ftell(stream);
    if (length < 0 || length > 16 * 1024 * 1024)
        fail("input file is larger than 16 MiB");
    rewind(stream);

    struct file_bytes file = {
        .data = malloc((size_t)length + 1),
        .size = (size_t)length,
    };
    if (!file.data)
        fail("out of memory");
    if (fread(file.data, 1, file.size, stream) != file.size || ferror(stream))
        fail("could not read input file");
    file.data[file.size] = 0;

    if (fclose(stream))
        fail("could not close input file");
    return file;
}

void write_new_file(const char *path, const void *data, size_t size,
                    unsigned mode) {
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, (mode_t)mode);
    if (fd < 0) {
        perror(path);
        exit(1);
    }

    const uint8_t *next = data;
    while (size) {
        ssize_t written = write(fd, next, size);
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0)
            fail("could not write output file");

        next += written;
        size -= (size_t)written;
    }

    if (fsync(fd))
        fail("could not flush output file");
    if (close(fd))
        fail("could not close output file");
}

void make_path(char path[PATH_BUFFER_BYTES], const char *directory,
               const char *name) {
    int length = snprintf(path, PATH_BUFFER_BYTES, "%s/%s", directory, name);
    if (length < 0 || length >= PATH_BUFFER_BYTES)
        fail("path is too long");
}

static void digest_to_hex(const uint8_t digest[32], char hex[65]) {
    static const char digits[] = "0123456789abcdef";
    for (unsigned i = 0; i < 32; i++) {
        hex[2 * i] = digits[digest[i] >> 4];
        hex[2 * i + 1] = digits[digest[i] & 0xf];
    }
    hex[64] = 0;
}

int firmware_hash_matches(enum boot_file file, int patched, const void *data,
                          size_t size) {
    const char *expected = NULL;

    if (file == BOOTCODE_FILE)
        expected =
            "b5928ef5253774362014f9e7de856397a932514fe1bc5d7f7817a73c0e10e863";
    else if (file == FIXUP_FILE)
        expected =
            "35a9e40cb8a7d5a2a962532b5c8e852ff285cebeaecf1b58ca3d3afacce8cb35";
    else if (file == START_FILE && patched)
        expected =
            "e3e7fa698276f02b01a02c4b8bee07397b5131667c757516498c1817880e0cfe";
    else if (file == START_FILE)
        expected =
            "12d64f6748bc4655ccbbdcb1ed86d36271d4ed972947d7a0170ab2972fefa44b";
    else
        return 0;

    uint8_t digest[32];
    char actual[65];
    lab_sha256(data, size, digest);
    digest_to_hex(digest, actual);
    return !strcmp(actual, expected);
}
