#include "lab.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    if (argc != 3)
        fail("usage: patch-start ORIGINAL-START_CD.ELF PATCHED-START_CD.ELF");

    struct file_bytes firmware = read_file(argv[1]);
    if (!firmware_hash_matches(START_FILE, 0, firmware.data, firmware.size))
        fail("input is not the lab's original start_cd.elf");
    if (!patch_start_firmware(firmware.data, firmware.size))
        fail("patch was not applied; finish code/check2/patch-start.c");
    if (!firmware_hash_matches(START_FILE, 1, firmware.data, firmware.size))
        fail("patched firmware has the wrong hash");

    write_new_file(argv[2], firmware.data, firmware.size, 0644);
    free(firmware.data);
    puts("Wrote patched start_cd.elf.");
    return 0;
}
