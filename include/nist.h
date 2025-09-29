#ifndef NIST_H
#define NIST_H

#include "ata.h"
#include "detectDevice.h"

// NIST 800-88 Sanitization Levels
typedef enum {
    NIST_CLEAR = 1,
    NIST_PURGE = 2, 
    NIST_DESTROY = 3
} nist_sanitization_level_t;


// NIST CLEAR implementation for ATA devices
int nist_ata_clear(const char* device, ata_device_info_t* info);

// NIST PURGE implementation for ATA devices
int nist_ata_purge(const char* device, ata_device_info_t* info);

// NIST DESTROY guidance
int nist_ata_destroy_guidance(const char* device, ata_device_info_t* info);

// Generate NIST certificate
int generate_nist_certificate(ata_device_info_t* info, nist_sanitization_level_t level);

#endif
