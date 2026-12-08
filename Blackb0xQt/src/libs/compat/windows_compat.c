#include "windows_compat.h"

#if defined(_WIN32) && !defined(__GNUC__)

#include <string.h>
#include <stdlib.h>
#include <windows.h>
#include <wincrypt.h>

// memmem implementation for Windows
void* memmem(const void* haystack, size_t haystack_len, const void* needle, size_t needle_len) {
    if (!haystack || !needle || haystack_len == 0 || needle_len == 0 || needle_len > haystack_len) {
        return NULL;
    }
    
    const unsigned char* h = (const unsigned char*)haystack;
    const unsigned char* n = (const unsigned char*)needle;
    
    for (size_t i = 0; i <= haystack_len - needle_len; ++i) {
        if (h[i] == n[0]) {
            if (needle_len == 1 || memcmp(h + i, n, needle_len) == 0) {
                return (void*)(h + i);
            }
        }
    }
    
    return NULL;
}

// arc4random_uniform implementation using Windows CryptoAPI
uint32_t arc4random_uniform(uint32_t upper_bound) {
    if (upper_bound == 0) return 0;
    
    HCRYPTPROV hProv = 0;
    if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_SILENT)) {
        // Fallback to rand() if crypto fails
        return (uint32_t)rand() % upper_bound;
    }
    
    uint32_t result;
    if (!CryptGenRandom(hProv, sizeof(result), (BYTE*)&result)) {
        CryptReleaseContext(hProv, 0);
        return (uint32_t)rand() % upper_bound;
    }
    
    CryptReleaseContext(hProv, 0);
    
    // Avoid modulo bias
    uint32_t min = UINT32_MAX - (UINT32_MAX % upper_bound);
    while (result >= min) {
        if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_SILENT)) {
            return (uint32_t)rand() % upper_bound;
        }
        CryptGenRandom(hProv, sizeof(result), (BYTE*)&result);
        CryptReleaseContext(hProv, 0);
    }
    
    return result % upper_bound;
}

#endif // _WIN32
