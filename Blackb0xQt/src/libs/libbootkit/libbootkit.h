#ifndef libbootkit_H
#define libbootkit_H

#include <stdbool.h>
#include <sys/types.h>
#include <libirecovery.h>

#ifdef __cplusplus
extern "C" {
#endif

int dfu_boot(irecv_client_t client, const char *bootloader, size_t bootloader_length, bool debug);

#endif

#ifdef __cplusplus
}
#endif
