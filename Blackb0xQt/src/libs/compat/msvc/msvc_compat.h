#pragma once

/* Compatibility layer for MSVC / clang-cl.
   This file is force-included into every C and C++ translation unit on
   Windows by CMake.  Keep it limited to safe, identifier-only helpers:
   do NOT define POSIX file-descriptor aliases (open/read/close/...) here,
   because they would rewrite unrelated identifiers in Qt headers.
   Those aliases live in the <unistd.h> shim instead. */

#if defined(_MSC_VER)

#include <string.h>
#include <stdlib.h>
#include <io.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <intrin.h>

/* GNU extensions used by the vendored C sources.  clang-cl understands
   them natively, so only emulate them for the real MSVC compiler. */
#if !defined(__clang__)
#define __attribute__(x)
#define __builtin_bswap32(x) _byteswap_ulong(x)
#define __builtin_bswap16(x) _byteswap_ushort(x)
#define __builtin_expect(expr, expected) (expr)
#endif

#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#ifndef strdup
#define strdup _strdup
#endif
#ifndef bzero
#define bzero(ptr, len) memset((ptr), 0, (len))
#endif

#endif /* _MSC_VER */
