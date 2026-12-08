#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && !defined(__GNUC__)

// memmem - find a substring in a memory block (GNU extension)
void* memmem(const void* haystack, size_t haystack_len, const void* needle, size_t needle_len);

// arc4random_uniform - generate random number (BSD)
uint32_t arc4random_uniform(uint32_t upper_bound);

#endif

#ifdef __cplusplus
}
#endif
