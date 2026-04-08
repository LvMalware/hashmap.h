/*
 *  sha256.h - implementation of SHA-256 hashing algorithm
 *  Copyright (C) 2026 Lucas V. Araujo <root@lva.sh>
 * 
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __SHA256_H
#define __SHA256_H

#include <stdint.h>
#include <string.h>

#define SHA256_BLOCK_LENGTH 64
#define SHA256_DIGEST_LENGTH 32

#define ROTR(x, y) (((x) >> (y)) | ((x) << (32 - (y))))

#if __BYTE_ORDER == __LITTLE_ENDIAN
#define LE2BE32(x) (((0xFF000000 & x) >> 24) | ((0xFF0000 & x) >> 8) | ((0xFF00 & x) << 8) | ((0xFF & x) << 24))
#elif __BYTE_ORDER == __BIG_ENDIAN
#define LE2BE32(x) (x)
#else
#error "Can't identify byte order"
#endif /* __BYTE_ORDER */


static const uint32_t sha256_round_consts[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

typedef struct SHA256_context {
    uint32_t    h0;
    uint32_t    h1;
    uint32_t    h2;
    uint32_t    h3;
    uint32_t    h4;
    uint32_t    h5;
    uint32_t    h6;
    uint32_t    h7;

    size_t      pending;
    size_t      total_size;
    uint8_t     buffer[SHA256_BLOCK_LENGTH];
} SHA256_context;

static inline void __sha256_update(SHA256_context *const ctx, const uint8_t *block) {
    uint32_t i, w[64] = {0};
    const uint32_t *p = (uint32_t *)block;

    for (i = 0; i < 16; i ++) w[i] = LE2BE32(p[i]);

    for (i = 16; i < 64; i ++) {
        uint32_t s0 = ROTR(w[i-15], 7) ^ ROTR(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = ROTR(w[i-2], 17) ^ ROTR(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }

    uint32_t a = ctx->h0;
    uint32_t b = ctx->h1;
    uint32_t c = ctx->h2;
    uint32_t d = ctx->h3;
    uint32_t e = ctx->h4;
    uint32_t f = ctx->h5;
    uint32_t g = ctx->h6;
    uint32_t h = ctx->h7;

    for (i = 0; i < 64; i ++) {
        uint32_t s1 = ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + s1 + ch + sha256_round_consts[i] + w[i];
        uint32_t s0 = ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = s0 + maj;
 
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    ctx->h0 += a;
    ctx->h1 += b;
    ctx->h2 += c;
    ctx->h3 += d;
    ctx->h4 += e;
    ctx->h5 += f;
    ctx->h6 += g;
    ctx->h7 += h;
}

static inline void sha256_init(SHA256_context *const ctx) {
    ctx->h0 = 0x6a09e667;
    ctx->h1 = 0xbb67ae85;
    ctx->h2 = 0x3c6ef372;
    ctx->h3 = 0xa54ff53a;
    ctx->h4 = 0x510e527f;
    ctx->h5 = 0x9b05688c;
    ctx->h6 = 0x1f83d9ab;
    ctx->h7 = 0x5be0cd19;

    ctx->pending = 0;
    ctx->total_size = 0;
}

static inline void sha256_update(SHA256_context *const ctx, const uint8_t *data, size_t size) {
    ctx->total_size += size;

    size_t i = 0;
    while (i < size && ctx->pending < SHA256_BLOCK_LENGTH) ctx->buffer[ctx->pending ++] = data[i ++];

    if (ctx->pending < SHA256_BLOCK_LENGTH) return;

    __sha256_update(ctx, ctx->buffer);
    ctx->pending = 0;

    while ((i + SHA256_BLOCK_LENGTH) <= size) {
        __sha256_update(ctx, data + i);
        i += SHA256_BLOCK_LENGTH;
    }

    while (i < size) ctx->buffer[ctx->pending ++] = data[i ++];
}

static inline void sha256_final(SHA256_context *const ctx, uint8_t digest[SHA256_DIGEST_LENGTH]) {
    ctx->buffer[ctx->pending ++] = 0x80;

    if (ctx->pending > 56) {
        while (ctx->pending < SHA256_BLOCK_LENGTH) ctx->buffer[ctx->pending ++] = 0;
        __sha256_update(ctx, ctx->buffer);
        ctx->pending = 0;
    }

    while (ctx->pending < 56) ctx->buffer[ctx->pending ++] = 0;

    uint64_t i = SHA256_BLOCK_LENGTH - 1, ml = ctx->total_size * 8;

    while (i >= ctx->pending) {
        ctx->buffer[i --] = ml & 0xff;
        ml >>= 8;
    }

    __sha256_update(ctx, ctx->buffer);

    uint32_t *word = (uint32_t *)digest;

    *word++ = LE2BE32(ctx->h0);
    *word++ = LE2BE32(ctx->h1);
    *word++ = LE2BE32(ctx->h2);
    *word++ = LE2BE32(ctx->h3);
    *word++ = LE2BE32(ctx->h4);
    *word++ = LE2BE32(ctx->h5);
    *word++ = LE2BE32(ctx->h6);
    *word++ = LE2BE32(ctx->h7);

    sha256_init(ctx);
}

static inline void sha256_sum(uint8_t digest[SHA256_DIGEST_LENGTH], const uint8_t *data, size_t size) {
    SHA256_context ctx = {0};
    sha256_init(&ctx);
    sha256_update(&ctx, data, size);
    sha256_final(&ctx, digest);
}


#endif /* sha256.h */
