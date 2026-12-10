#ifndef SHA256SUM_SHA256_CORE_H_
#define SHA256SUM_SHA256_CORE_H_

// SHA-256 (FIPS 180-4) with two backends, picked at runtime:
//
//  - Built-in: a self-contained implementation that runs on every Windows
//    version. CNG (bcrypt.dll) needs Vista+, and CryptoAPI only gained SHA-256
//    with XP SP3 / Server 2003.
//  - bcrypt: hashes through the OS with CNG, when the OS has it.
//
// Sha256LoadBcrypt, called once at startup, looks for bcrypt.dll and sets
// g_useBcrypt. Nothing links against bcrypt.dll: it is loaded with LoadLibrary
// and its functions are looked up with GetProcAddress, so the same binary
// runs with or without it. Until Sha256LoadBcrypt is called, and whenever it
// finds no usable bcrypt.dll, the built-in implementation is used.
//
// Define SHA256_NO_BCRYPT at build time to leave the bcrypt lookup out, so
// the built-in implementation is used everywhere.
//
// Usage: Sha256Init, any number of Sha256Update, Sha256Final, then Sha256Free.
// Sha256Free may be called at any point after Sha256Init (also when a call
// failed or the hash is abandoned) and more than once.

#include "framework.h"

#define SHA256_DIGEST_SIZE 32
#define SHA256_BLOCK_SIZE 64

// Only the bcrypt backend can fail; the built-in one always returns SHA256_OK.
typedef enum sha256_status
{
    SHA256_OK = 0,
    SHA256_FAILED_TO_HASH,
    SHA256_FAILED_TO_FINISH_HASH,
} Sha256Status;

typedef struct sha256_ctx
{
    BOOL useBcrypt; // backend chosen by Sha256Init for this hash
    long osStatus;  // NTSTATUS of the bcrypt call that failed, 0 otherwise

    // built-in backend
    unsigned int state[8];
    unsigned __int64 totalLen; // bytes hashed so far
    unsigned char block[SHA256_BLOCK_SIZE];
    size_t blockLen; // bytes currently buffered in block

    // bcrypt backend
    void* hAlg;
    void* hHash;
    unsigned char* pbHashObject;
} Sha256Ctx;

#ifdef __cplusplus
extern "C" {
#endif

// Whether new hashes go through bcrypt.dll. Set by Sha256LoadBcrypt; clearing
// it forces the built-in implementation. Setting it only has an effect when
// Sha256LoadBcrypt succeeded.
extern BOOL g_useBcrypt;

// Tries to load bcrypt.dll and stores the result in g_useBcrypt, which is
// also the return value. Call it once, early in startup.
BOOL Sha256LoadBcrypt(void);

// If the OS implementation can't be set up for a hash, Sha256Init quietly uses
// the built-in one for it, so it has nothing to report.
void Sha256Init(Sha256Ctx* ctx);
Sha256Status Sha256Update(Sha256Ctx* ctx, const void* data, size_t len);
Sha256Status Sha256Final(Sha256Ctx* ctx, unsigned char digest[SHA256_DIGEST_SIZE]);
void Sha256Free(Sha256Ctx* ctx);

#ifdef __cplusplus
}
#endif

#endif // SHA256SUM_SHA256_CORE_H_
