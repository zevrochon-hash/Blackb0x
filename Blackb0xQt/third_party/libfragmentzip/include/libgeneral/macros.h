#pragma once

/* Minimal subset of tihmstar's libgeneral macros used by libfragmentzip.
   Vendored here so the library builds without the full libgeneral package. */

#include <stdio.h>
#include <stdlib.h>

#define cassure(cond)                                                          \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "[fragmentzip] cassure failed: %s (%s:%d)\n",      \
                    #cond, __FILE__, __LINE__);                                \
            goto error;                                                        \
        }                                                                      \
    } while (0)

#define retassure(cond) cassure(cond)
#define assure(cond) cassure(cond)

#define VERSION_STRING "1.0.0"

#ifndef safeFree
#define safeFree(ptr)                                                          \
    do {                                                                       \
        if (ptr) {                                                             \
            free(ptr);                                                         \
            (ptr) = NULL;                                                      \
        }                                                                      \
    } while (0)
#endif

#ifndef safeFreeCustom
#define safeFreeCustom(ptr, freefunc)                                          \
    do {                                                                       \
        if (ptr) {                                                             \
            freefunc(ptr);                                                     \
            (ptr) = NULL;                                                      \
        }                                                                      \
    } while (0)
#endif
