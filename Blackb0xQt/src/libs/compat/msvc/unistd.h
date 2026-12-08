#pragma once

/* Minimal unistd.h replacement for MSVC / clang-cl.
   Only included by C sources and by device_manager.cpp, which use the
   POSIX file-descriptor API. */

#if defined(_MSC_VER)
#include <io.h>
#include <process.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

#ifndef open
#define open _open
#endif
#ifndef read
#define read _read
#endif
#ifndef write
#define write _write
#endif
#ifndef close
#define close _close
#endif
#ifndef lseek
#define lseek _lseeki64
#endif
#ifndef unlink
#define unlink _unlink
#endif
#else
#include <unistd.h>
#endif
