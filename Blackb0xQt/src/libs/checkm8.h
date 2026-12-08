#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Checkm8 configuration structure
typedef struct {
    uint16_t large_leak;
    uint16_t hole;
    int overwrite_offset;
    uint16_t leak;
    unsigned char* overwrite;
    size_t overwrite_len;
    unsigned char* payload;
    size_t payload_len;
} checkm8_config_t;

// Exploit configuration for CPID
int get_exploit_configuration(uint16_t cpid, checkm8_config_t* config);

// Payload configuration for device
int get_payload_configuration(uint16_t cpid, const char* identifier, checkm8_config_t* config);

// Payload data (from checkm8_payload.h)
extern const unsigned char checkm8_payload_8947[];
extern const size_t checkm8_payload_length_armv7;

// S5L8947X overwrite data
extern const unsigned char S518947X_OVERWRITE[];

#ifdef __cplusplus
}
#endif
