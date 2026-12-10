// Standalone SHA256 implementation for legacy Windows

#include "sha256_core.h"

typedef unsigned int u32;

static const u32 K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void Sha256Transform(u32 state[8], const unsigned char* p)
{
    u32 w[64];
    u32 a, b, c, d, e, f, g, h;
    int i;

    for (i = 0; i < 16; ++i, p += 4)
    {
        w[i] = ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
    }
    for (i = 16; i < 64; ++i)
    {
        u32 s0 = ROTR(w[i - 15], 7) ^ ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        u32 s1 = ROTR(w[i - 2], 17) ^ ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    a = state[0]; b = state[1]; c = state[2]; d = state[3];
    e = state[4]; f = state[5]; g = state[6]; h = state[7];

    for (i = 0; i < 64; ++i)
    {
        u32 S1 = ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25);
        u32 ch = (e & f) ^ (~e & g);
        u32 t1 = h + S1 + ch + K[i] + w[i];
        u32 S0 = ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22);
        u32 maj = (a & b) ^ (a & c) ^ (b & c);
        u32 t2 = S0 + maj;

        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

void Sha256Init(Sha256Ctx* ctx)
{
    ctx->state[0] = 0x6a09e667;
    ctx->state[1] = 0xbb67ae85;
    ctx->state[2] = 0x3c6ef372;
    ctx->state[3] = 0xa54ff53a;
    ctx->state[4] = 0x510e527f;
    ctx->state[5] = 0x9b05688c;
    ctx->state[6] = 0x1f83d9ab;
    ctx->state[7] = 0x5be0cd19;
    ctx->totalLen = 0;
    ctx->blockLen = 0;
}

void Sha256Update(Sha256Ctx* ctx, const void* data, size_t len)
{
    const unsigned char* p = (const unsigned char*)data;

    ctx->totalLen += len;

    // top up a partially filled block first
    if (ctx->blockLen > 0)
    {
        size_t take = SHA256_BLOCK_SIZE - ctx->blockLen;
        if (take > len)
        {
            take = len;
        }
        memcpy(ctx->block + ctx->blockLen, p, take);
        ctx->blockLen += take;
        p += take;
        len -= take;

        if (ctx->blockLen < SHA256_BLOCK_SIZE)
        {
            return;
        }
        Sha256Transform(ctx->state, ctx->block);
        ctx->blockLen = 0;
    }

    for (; len >= SHA256_BLOCK_SIZE; p += SHA256_BLOCK_SIZE, len -= SHA256_BLOCK_SIZE)
    {
        Sha256Transform(ctx->state, p);
    }

    if (len > 0)
    {
        memcpy(ctx->block, p, len);
        ctx->blockLen = len;
    }
}

void Sha256Final(Sha256Ctx* ctx, unsigned char digest[SHA256_DIGEST_SIZE])
{
    unsigned __int64 bitLen = ctx->totalLen * 8;
    int i;

    ctx->block[ctx->blockLen++] = 0x80;

    // no room left for the 8 byte length: pad out this block and start another
    if (ctx->blockLen > SHA256_BLOCK_SIZE - 8)
    {
        memset(ctx->block + ctx->blockLen, 0, SHA256_BLOCK_SIZE - ctx->blockLen);
        Sha256Transform(ctx->state, ctx->block);
        ctx->blockLen = 0;
    }
    memset(ctx->block + ctx->blockLen, 0, SHA256_BLOCK_SIZE - 8 - ctx->blockLen);

    for (i = 0; i < 8; ++i)
    {
        ctx->block[SHA256_BLOCK_SIZE - 1 - i] = (unsigned char)(bitLen >> (8 * i));
    }
    Sha256Transform(ctx->state, ctx->block);

    for (i = 0; i < 8; ++i)
    {
        digest[i * 4 + 0] = (unsigned char)(ctx->state[i] >> 24);
        digest[i * 4 + 1] = (unsigned char)(ctx->state[i] >> 16);
        digest[i * 4 + 2] = (unsigned char)(ctx->state[i] >> 8);
        digest[i * 4 + 3] = (unsigned char)(ctx->state[i]);
    }

    memset(ctx, 0, sizeof(*ctx));
}
