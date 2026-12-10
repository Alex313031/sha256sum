// SHA256 implementation: standalone for legacy Windows, with an optional
// path through the OS (CNG, bcrypt.dll) that is detected and bound at runtime

#include "sha256_core.h"

// Built-in implementation #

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

static void BuiltinInit(Sha256Ctx* ctx)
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

static void BuiltinUpdate(Sha256Ctx* ctx, const unsigned char* p, size_t len)
{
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

static void BuiltinFinal(Sha256Ctx* ctx, unsigned char digest[SHA256_DIGEST_SIZE])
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
}

// bcrypt.dll (CNG), bound at runtime #

BOOL g_useBcrypt = FALSE;

// The parts of <bcrypt.h> that are needed, declared here so nothing depends on
// the header or the import library being available for the target.
#define SHA256_NT_SUCCESS(status) ((status) >= 0)

typedef LONG (WINAPI *BCryptOpenAlgorithmProviderFn)(void** phAlgorithm, LPCWSTR pszAlgId, LPCWSTR pszImplementation, ULONG dwFlags);
typedef LONG (WINAPI *BCryptCloseAlgorithmProviderFn)(void* hAlgorithm, ULONG dwFlags);
typedef LONG (WINAPI *BCryptGetPropertyFn)(void* hObject, LPCWSTR pszProperty, PUCHAR pbOutput, ULONG cbOutput, ULONG* pcbResult, ULONG dwFlags);
typedef LONG (WINAPI *BCryptCreateHashFn)(void* hAlgorithm, void** phHash, PUCHAR pbHashObject, ULONG cbHashObject, PUCHAR pbSecret, ULONG cbSecret, ULONG dwFlags);
typedef LONG (WINAPI *BCryptHashDataFn)(void* hHash, PUCHAR pbInput, ULONG cbInput, ULONG dwFlags);
typedef LONG (WINAPI *BCryptFinishHashFn)(void* hHash, PUCHAR pbOutput, ULONG cbOutput, ULONG dwFlags);
typedef LONG (WINAPI *BCryptDestroyHashFn)(void* hHash);

static struct
{
    HMODULE dll; // non-NULL once every function below is bound
    BCryptOpenAlgorithmProviderFn OpenAlgorithmProvider;
    BCryptCloseAlgorithmProviderFn CloseAlgorithmProvider;
    BCryptGetPropertyFn GetProperty;
    BCryptCreateHashFn CreateHash;
    BCryptHashDataFn HashData;
    BCryptFinishHashFn FinishHash;
    BCryptDestroyHashFn DestroyHash;
} g_bcrypt;

BOOL Sha256LoadBcrypt(void)
{
#ifndef SHA256_NO_BCRYPT
    if (g_bcrypt.dll == NULL)
    {
        // Load it from the system directory by full path, so a bcrypt.dll
        // planted next to the program or in the current directory isn't used.
        static const WCHAR dllName[] = L"\\bcrypt.dll";
        WCHAR path[MAX_PATH];
        HMODULE dll = NULL;
        UINT len = GetSystemDirectoryW(path, MAX_PATH);

        if (len > 0 && len + _countof(dllName) <= MAX_PATH)
        {
            memcpy(path + len, dllName, sizeof(dllName));
            dll = LoadLibraryW(path);
        }

        if (dll != NULL)
        {
            g_bcrypt.OpenAlgorithmProvider = (BCryptOpenAlgorithmProviderFn)GetProcAddress(dll, "BCryptOpenAlgorithmProvider");
            g_bcrypt.CloseAlgorithmProvider = (BCryptCloseAlgorithmProviderFn)GetProcAddress(dll, "BCryptCloseAlgorithmProvider");
            g_bcrypt.GetProperty = (BCryptGetPropertyFn)GetProcAddress(dll, "BCryptGetProperty");
            g_bcrypt.CreateHash = (BCryptCreateHashFn)GetProcAddress(dll, "BCryptCreateHash");
            g_bcrypt.HashData = (BCryptHashDataFn)GetProcAddress(dll, "BCryptHashData");
            g_bcrypt.FinishHash = (BCryptFinishHashFn)GetProcAddress(dll, "BCryptFinishHash");
            g_bcrypt.DestroyHash = (BCryptDestroyHashFn)GetProcAddress(dll, "BCryptDestroyHash");

            if (g_bcrypt.OpenAlgorithmProvider && g_bcrypt.CloseAlgorithmProvider && g_bcrypt.GetProperty &&
                g_bcrypt.CreateHash && g_bcrypt.HashData && g_bcrypt.FinishHash && g_bcrypt.DestroyHash)
            {
                g_bcrypt.dll = dll;
            }
            else
            {
                FreeLibrary(dll);
            }
        }
    }
#endif // !SHA256_NO_BCRYPT

    g_useBcrypt = g_bcrypt.dll != NULL;
    return g_useBcrypt;
}

static void BcryptFree(Sha256Ctx* ctx)
{
    // the hash lives inside pbHashObject and belongs to hAlg, so it goes first
    if (ctx->hHash)
    {
        g_bcrypt.DestroyHash(ctx->hHash);
        ctx->hHash = NULL;
    }

    if (ctx->hAlg)
    {
        g_bcrypt.CloseAlgorithmProvider(ctx->hAlg, 0);
        ctx->hAlg = NULL;
    }

    if (ctx->pbHashObject)
    {
        HeapFree(GetProcessHeap(), 0, ctx->pbHashObject);
        ctx->pbHashObject = NULL;
    }
}

static BOOL BcryptInit(Sha256Ctx* ctx)
{
    DWORD cbData = 0,
          cbHash = 0,
          cbHashObject = 0;

    // open an algorithm handle
    if (!SHA256_NT_SUCCESS(g_bcrypt.OpenAlgorithmProvider(&ctx->hAlg, L"SHA256", NULL, 0)))
    {
        ctx->hAlg = NULL;
        return FALSE;
    }

    // calculate the size of the buffer to hold the hash object
    if (!SHA256_NT_SUCCESS(g_bcrypt.GetProperty(ctx->hAlg, L"ObjectLength", (PUCHAR)&cbHashObject, sizeof(DWORD), &cbData, 0)))
    {
        goto Fail;
    }

    // the length of the hash has to match the caller's digest buffer
    if (!SHA256_NT_SUCCESS(g_bcrypt.GetProperty(ctx->hAlg, L"HashDigestLength", (PUCHAR)&cbHash, sizeof(DWORD), &cbData, 0)) ||
        cbHash != SHA256_DIGEST_SIZE)
    {
        goto Fail;
    }

    // allocate the hash object on the heap
    ctx->pbHashObject = (unsigned char*)HeapAlloc(GetProcessHeap(), 0, cbHashObject);
    if (NULL == ctx->pbHashObject)
    {
        goto Fail;
    }

    // create a hash
    if (!SHA256_NT_SUCCESS(g_bcrypt.CreateHash(ctx->hAlg, &ctx->hHash, ctx->pbHashObject, cbHashObject, NULL, 0, 0)))
    {
        ctx->hHash = NULL;
        goto Fail;
    }

    return TRUE;

Fail:
    BcryptFree(ctx);
    return FALSE;
}

// Public interface #

void Sha256Init(Sha256Ctx* ctx)
{
    memset(ctx, 0, sizeof(*ctx));

    if (g_useBcrypt && g_bcrypt.dll != NULL && BcryptInit(ctx))
    {
        ctx->useBcrypt = TRUE;
        return;
    }

    BuiltinInit(ctx);
}

Sha256Status Sha256Update(Sha256Ctx* ctx, const void* data, size_t len)
{
    const unsigned char* p = (const unsigned char*)data;

    if (!ctx->useBcrypt)
    {
        BuiltinUpdate(ctx, p, len);
        return SHA256_OK;
    }

    // BCryptHashData takes a ULONG length
    while (len > 0)
    {
        ULONG chunk = len > 0x40000000 ? 0x40000000 : (ULONG)len;
        LONG hashStatus = g_bcrypt.HashData(ctx->hHash, (PUCHAR)p, chunk, 0);

        if (!SHA256_NT_SUCCESS(hashStatus))
        {
            ctx->osStatus = hashStatus;
            return SHA256_FAILED_TO_HASH;
        }
        p += chunk;
        len -= chunk;
    }

    return SHA256_OK;
}

Sha256Status Sha256Final(Sha256Ctx* ctx, unsigned char digest[SHA256_DIGEST_SIZE])
{
    if (ctx->useBcrypt)
    {
        LONG hashStatus = g_bcrypt.FinishHash(ctx->hHash, digest, SHA256_DIGEST_SIZE, 0);

        if (!SHA256_NT_SUCCESS(hashStatus))
        {
            ctx->osStatus = hashStatus;
            return SHA256_FAILED_TO_FINISH_HASH;
        }
    }
    else
    {
        BuiltinFinal(ctx, digest);
    }

    Sha256Free(ctx);
    return SHA256_OK;
}

void Sha256Free(Sha256Ctx* ctx)
{
    long osStatus = ctx->osStatus;

    if (ctx->useBcrypt)
    {
        BcryptFree(ctx);
    }

    // keep the failure code readable after cleanup
    memset(ctx, 0, sizeof(*ctx));
    ctx->osStatus = osStatus;
}
