#pragma once

/* Minimal strings.h replacement for MSVC / clang-cl. */

#include <string.h>

#if defined(_MSC_VER)
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#endif
