#ifndef SHA256SUM_SHA256_CORE_H_
#define SHA256SUM_SHA256_CORE_H_

// Self-contained SHA-256 (FIPS 180-4).
//
// Used instead of the OS crypto providers so the program runs on every
// Windows version: CNG (bcrypt.dll) needs Vista+, and CryptoAPI only gained
// SHA-256 with XP SP3 / Server 2003.

#include "framework.h"

#define SHA256_DIGEST_SIZE 32
#define SHA256_BLOCK_SIZE 64

typedef struct sha256_ctx
{
    unsigned int state[8];
    unsigned __int64 totalLen; // bytes hashed so far
    unsigned char block[SHA256_BLOCK_SIZE];
    size_t blockLen; // bytes currently buffered in block
} Sha256Ctx;

#ifdef __cplusplus
extern "C" {
#endif

void Sha256Init(Sha256Ctx* ctx);
void Sha256Update(Sha256Ctx* ctx, const void* data, size_t len);
void Sha256Final(Sha256Ctx* ctx, unsigned char digest[SHA256_DIGEST_SIZE]);

#ifdef __cplusplus
}
#endif

#endif // SHA256SUM_SHA256_CORE_H_
