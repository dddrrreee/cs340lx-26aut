#include "lab.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static void write_words(FILE *stream, const char *field,
                        const uint32_t *words, unsigned count) {
    fprintf(stream, ".%s = {\n", field);
    for (unsigned i = 0; i < count; i++) {
        fprintf(stream, "    0x%08xu,", words[i]);
        fputc(i % 6 == 5 ? '\n' : ' ', stream);
    }
    fprintf(stream, "\n},\n");
}

static void write_key(FILE *stream, const char *field,
                      const uint8_t key[KEY_BYTES]) {
    fprintf(stream, ".%s = {\n    ", field);
    for (unsigned i = 0; i < KEY_BYTES; i++) {
        fprintf(stream, "0x%02x,", key[i]);
        fputc(i == 7 ? '\n' : ' ', stream);
        if (i == 7)
            fputs("    ", stream);
    }
    fprintf(stream, "\n},\n");
}

static void parse_otp_dump(const char *text,
                           uint32_t rows[OTP_ROW_COUNT]) {
    unsigned char seen[OTP_ROW_COUNT] = {0};
    char *line = (char *)text;

    while (line && *line) {
        char *next_line = strchr(line, '\n');
        if (next_line)
            *next_line++ = 0;

        if (isdigit((unsigned char)*line) && strchr(line, ':')) {
            unsigned row;
            unsigned value;
            char extra;
            int value_start = 0, value_end = 0;

            if (sscanf(line, "%u: %n%8x%n %c", &row, &value_start,
                       &value, &value_end, &extra) != 2 ||
                value_end - value_start != 8 ||
                row < OTP_FIRST_ROW || row > OTP_LAST_ROW)
                fail("malformed OTP line; expected ROW: 8-HEX-DIGIT-VALUE");
            for (int i = value_start; i < value_end; i++)
                if (!isxdigit((unsigned char)line[i]))
                    fail("malformed OTP line; expected ROW: 8-HEX-DIGIT-VALUE");
            if (OTP_ROW(seen, row))
                fail("OTP dump contains a duplicate row");

            OTP_ROW(seen, row) = 1;
            OTP_ROW(rows, row) = value;
        }
        line = next_line;
    }

    for (unsigned row = OTP_FIRST_ROW; row <= OTP_LAST_ROW; row++)
        if (!OTP_ROW(seen, row))
            fail("OTP dump must contain every row from 8 through 66");
}

static void save_plan_header(const char *directory,
                             const struct key_plan *plan) {
    char *header = NULL;
    size_t header_size = 0;
    FILE *stream = open_memstream(&header, &header_size);
    if (!stream)
        fail("could not create key-plan.h");

    fputs("/* Private data for one board. Do not submit this file. */\n"
          "#include \"keys.h\"\n"
          "static const struct key_plan planned = {\n",
          stream);
    write_words(stream, "initial_rows", plan->initial_rows, OTP_ROW_COUNT);
    write_words(stream, "final_rows", plan->final_rows, OTP_ROW_COUNT);
    write_key(stream, "rom_key", plan->rom_key);
    write_key(stream, "firmware_key", plan->firmware_key);
    fputs("};\n", stream);

    if (fclose(stream))
        fail("could not finish key-plan.h");

    char path[PATH_BUFFER_BYTES];
    make_path(path, directory, "key-plan.h");
    write_new_file(path, header, header_size, 0600);
    free(header);
}

int main(int argc, char **argv) {
    if (argc != 3)
        fail("usage: keygen OTP-DUMP.txt NEW-PLAN-DIRECTORY");

    struct file_bytes dump = read_file(argv[1]);
    uint32_t initial_rows[OTP_ROW_COUNT] = {0};
    parse_otp_dump((char *)dump.data, initial_rows);

    if ((OTP_ROW(initial_rows, 17) | OTP_ROW(initial_rows, 18)) & 1u)
        fail("boot authentication is already enabled; use a fresh lab board");
    for (unsigned row = 36; row <= 39; row++)
        if (OTP_ROW(initial_rows, row))
            fail("OTP36-39 must be blank at the start of the lab");

    struct key_plan plan;
    if (!plan_key_change(initial_rows, &plan))
        fail("no valid key plan was produced; finish code/check1/keygen.c");

    const char *error = validate_key_plan(&plan);
    if (error)
        fail(error);
    if (memcmp(initial_rows, plan.initial_rows, sizeof initial_rows))
        fail("key planner changed its input snapshot");

    umask(077);
    if (mkdir(argv[2], 0700)) {
        perror(argv[2]);
        return 1;
    }

    char path[PATH_BUFFER_BYTES];
    make_path(path, argv[2], "rom.key");
    write_new_file(path, plan.rom_key, KEY_BYTES, 0600);
    make_path(path, argv[2], "firmware.key");
    write_new_file(path, plan.firmware_key, KEY_BYTES, 0600);
    save_plan_header(argv[2], &plan);

    memset(&plan, 0, sizeof plan);
    memset(dump.data, 0, dump.size);
    free(dump.data);
    puts("Wrote key-plan.h, rom.key, and firmware.key.");
    return 0;
}
