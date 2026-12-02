#ifndef SECURE_BOOT_SHA1_H
#define SECURE_BOOT_SHA1_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t state[5];
    uint64_t byte_count;
    uint8_t block[64];
    size_t block_bytes;
} sha1_ctx;

typedef struct {
    sha1_ctx inner;
    sha1_ctx outer;
} hmac_sha1_ctx;

void sha1_init(sha1_ctx *ctx);
void sha1_update(sha1_ctx *ctx, const void *data, size_t size);
void sha1_final(sha1_ctx *ctx, uint8_t digest[20]);

void hmac_sha1_init(hmac_sha1_ctx *ctx, const void *key, size_t key_size);
void hmac_sha1_update(hmac_sha1_ctx *ctx, const void *data, size_t size);
void hmac_sha1_final(hmac_sha1_ctx *ctx, uint8_t digest[20]);

#endif
