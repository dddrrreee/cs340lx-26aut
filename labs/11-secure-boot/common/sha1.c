#include "sha1.h"

#include <string.h>

static uint32_t rotate_left(uint32_t value, unsigned count) {
    return (value << count) | (value >> (32 - count));
}

static void sha1_compress(sha1_ctx *ctx, const uint8_t input[64]) {
    uint32_t words[80];
    for (unsigned i = 0; i < 16; i++)
        words[i] = (uint32_t)input[4 * i] << 24 |
                   (uint32_t)input[4 * i + 1] << 16 |
                   (uint32_t)input[4 * i + 2] << 8 |
                   input[4 * i + 3];
    for (unsigned i = 16; i < 80; i++)
        words[i] = rotate_left(words[i - 3] ^ words[i - 8] ^
                                   words[i - 14] ^ words[i - 16],
                               1);

    uint32_t a = ctx->state[0];
    uint32_t b = ctx->state[1];
    uint32_t c = ctx->state[2];
    uint32_t d = ctx->state[3];
    uint32_t e = ctx->state[4];

    for (unsigned i = 0; i < 80; i++) {
        uint32_t function;
        uint32_t constant;

        if (i < 20) {
            function = (b & c) | (~b & d);
            constant = 0x5a827999;
        } else if (i < 40) {
            function = b ^ c ^ d;
            constant = 0x6ed9eba1;
        } else if (i < 60) {
            function = (b & c) | (b & d) | (c & d);
            constant = 0x8f1bbcdc;
        } else {
            function = b ^ c ^ d;
            constant = 0xca62c1d6;
        }

        uint32_t next =
            rotate_left(a, 5) + function + e + constant + words[i];
        e = d;
        d = c;
        c = rotate_left(b, 30);
        b = a;
        a = next;
    }

    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
}

void sha1_init(sha1_ctx *ctx) {
    *ctx = (sha1_ctx){
        .state = {
            0x67452301,
            0xefcdab89,
            0x98badcfe,
            0x10325476,
            0xc3d2e1f0,
        },
    };
}

void sha1_update(sha1_ctx *ctx, const void *data, size_t size) {
    const uint8_t *next = data;
    ctx->byte_count += size;

    while (size) {
        size_t available = sizeof ctx->block - ctx->block_bytes;
        size_t take = size < available ? size : available;
        memcpy(ctx->block + ctx->block_bytes, next, take);
        ctx->block_bytes += take;
        next += take;
        size -= take;

        if (ctx->block_bytes == sizeof ctx->block) {
            sha1_compress(ctx, ctx->block);
            ctx->block_bytes = 0;
        }
    }
}

void sha1_final(sha1_ctx *ctx, uint8_t digest[20]) {
    uint64_t message_bits = ctx->byte_count * 8;
    uint8_t padding[128] = {0x80};
    size_t padding_size =
        ctx->block_bytes < 56 ? 56 - ctx->block_bytes
                              : 120 - ctx->block_bytes;
    sha1_update(ctx, padding, padding_size);

    for (unsigned i = 0; i < 8; i++)
        padding[i] = (uint8_t)(message_bits >> (56 - 8 * i));
    sha1_update(ctx, padding, 8);

    for (unsigned i = 0; i < 20; i++)
        digest[i] =
            (uint8_t)(ctx->state[i / 4] >> (24 - 8 * (i % 4)));
    memset(ctx, 0, sizeof *ctx);
}

void hmac_sha1_init(hmac_sha1_ctx *ctx, const void *key, size_t key_size) {
    uint8_t key_block[64] = {0};
    uint8_t inner_pad[64];
    uint8_t outer_pad[64];

    if (key_size > sizeof key_block) {
        sha1_ctx hash;
        sha1_init(&hash);
        sha1_update(&hash, key, key_size);
        sha1_final(&hash, key_block);
    } else if (key_size) {
        memcpy(key_block, key, key_size);
    }

    for (unsigned i = 0; i < sizeof key_block; i++) {
        inner_pad[i] = key_block[i] ^ 0x36;
        outer_pad[i] = key_block[i] ^ 0x5c;
    }

    sha1_init(&ctx->inner);
    sha1_update(&ctx->inner, inner_pad, sizeof inner_pad);
    sha1_init(&ctx->outer);
    sha1_update(&ctx->outer, outer_pad, sizeof outer_pad);
    memset(key_block, 0, sizeof key_block);
}

void hmac_sha1_update(hmac_sha1_ctx *ctx, const void *data, size_t size) {
    sha1_update(&ctx->inner, data, size);
}

void hmac_sha1_final(hmac_sha1_ctx *ctx, uint8_t digest[20]) {
    uint8_t inner_digest[20];
    sha1_final(&ctx->inner, inner_digest);
    sha1_update(&ctx->outer, inner_digest, sizeof inner_digest);
    sha1_final(&ctx->outer, digest);
    memset(inner_digest, 0, sizeof inner_digest);
}
