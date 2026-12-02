#include "lab.h"

#include <stdlib.h>

/*
 * given a valid tag, flip bit 0 of its first byte. output/input will only differ in the first bit
 */
int main(int argc, char **argv) {
    if (argc != 3)
        fail("usage: corrupt-tag VALID-TAG NEW-BAD-TAG");

    struct file_bytes tag = read_file(argv[1]);
    if (tag.size != HMAC_SHA1_BYTES)
        fail("input is not a 20-byte HMAC-SHA1 tag");

    tag.data[0] ^= 1u;
    write_new_file(argv[2], tag.data, tag.size, 0644);
    free(tag.data);
    return 0;
}
