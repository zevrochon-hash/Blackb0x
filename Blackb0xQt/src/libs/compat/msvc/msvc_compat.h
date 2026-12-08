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
