#ifndef DETECT_DEVICE_H
#define DETECT_DEVICE_H

#include <stdint.h>

// ATA Device Information
typedef struct {
    char device_path[256];
    char model[64];
    char serial[32];
    char firmware[16];
    uint64_t capacity_sectors;
    uint64_t capacity_bytes;
    int is_ssd;                     // 0=HDD, 1=SSD
    int supports_security_erase;    // ATA SECURITY ERASE UNIT
    int supports_sanitize;          // ATA SANITIZE DEVICE
    int supports_crypto_erase;      // Cryptographic erase capability
    int security_frozen;            // Security state
} ata_device_info_t;


// Detect and analyze ATA device
int detect_ata_device(const char* device, ata_device_info_t* info);

#endif
