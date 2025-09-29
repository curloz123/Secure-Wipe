#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#include "ata.h"
#include "nist.h"

// NIST CLEAR implementation for ATA devices
int nist_ata_clear(const char* device, ata_device_info_t* info) {
    printf("\nNIST SP 800-88 CLEAR SANITIZATION (ATA)\n");
    printf("═══════════════════════════════════════════\n");
    printf("Protection: Against simple non-invasive data recovery\n");
    printf("Methods: ATA SECURITY ERASE UNIT or single overwrite\n");
    printf("Reusable: Yes\n\n");

    time_t start_time = time(NULL);

    // For ATA devices, prefer SECURITY ERASE UNIT for CLEAR level
    if (info->supports_security_erase && !info->security_frozen) {
        printf("Using ATA SECURITY ERASE UNIT (CLEAR level)...\n");

        const char* password = "NIST_CLEAR_ERASE";

        if (ata_security_set_password(device, password) == 0) {
            if (ata_security_erase_unit(device, password) == 0) {
                printf("ATA SECURITY ERASE UNIT completed\n");
                goto clear_complete;
            }
        }
        printf("SECURITY ERASE failed, falling back to overwrite method\n");
    }

    // Fallback: Single-pass overwrite
    printf("Performing single-pass zero overwrite...\n");
    printf("Software overwrite not implemented in this ATA-focused version\n");
    printf("Use your bash script for software overwrite if hardware methods fail\n");
    return -1;

clear_complete:
    time_t end_time = time(NULL);
    printf("✅ NIST CLEAR (ATA) completed in %ld seconds\n", end_time - start_time);
    return 0;
}


// NIST PURGE implementation for ATA devices
int nist_ata_purge(const char* device, ata_device_info_t* info) {
    printf("\nNIST SP 800-88 PURGE SANITIZATION (ATA)\n");
    printf("═══════════════════════════════════════════\n");
    printf("Protection: Against state-of-the-art laboratory recovery\n");
    printf("Methods: ATA SANITIZE commands or Enhanced Security Erase\n");
    printf("Reusable: Yes\n\n");

    time_t start_time = time(NULL);

    // Method 1: Cryptographic erase for SSDs
    if (info->is_ssd && info->supports_crypto_erase && info->supports_sanitize) {
        printf("SSD with crypto erase - using SANITIZE CRYPTO SCRAMBLE...\n");
        if (ata_sanitize_crypto_scramble(device) == 0) {
            goto purge_complete;
        }
        printf("CRYPTO SCRAMBLE failed, trying BLOCK ERASE...\n");
    }

    // Method 2: Block erase sanitize
    if (info->supports_sanitize) {
        printf("Using ATA SANITIZE BLOCK ERASE...\n");
        if (ata_sanitize_block_erase(device) == 0) {
            goto purge_complete;
        }
        printf("SANITIZE BLOCK ERASE failed, trying Enhanced Security Erase...\n");
    }

    // Method 3: Enhanced Security Erase
    if (info->supports_security_erase && !info->security_frozen) {
        printf("Using Enhanced ATA SECURITY ERASE for PURGE level...\n");

        const char* password = "NIST_PURGE_ERASE";

        if (ata_security_set_password(device, password) == 0) {
            if (ata_security_erase_unit(device, password) == 0) {
                printf("Enhanced SECURITY ERASE completed\n");
                goto purge_complete;
            }
        }
    }

    printf("All ATA hardware sanitization methods failed\n");
    printf("Device may not support required ATA commands\n");
    printf("Check if security is frozen or device capabilities\n");
    return -1;

purge_complete:
    time_t end_time = time(NULL);
    printf("NIST PURGE (ATA) completed in %ld seconds\n", end_time - start_time);
    return 0;
}


// NIST DESTROY guidance
int nist_ata_destroy_guidance(const char* device, ata_device_info_t* info) {
    printf("\nNIST SP 800-88 DESTROY SANITIZATION\n");
    printf("════════════════════════════════════════\n");
    printf("Protection: Highest - renders media completely unusable\n");
    printf("Method: Physical destruction\n");
    printf("Reusable: No\n\n");

    printf("DESTROY requires PHYSICAL DESTRUCTION of the device\n\n");

    if (info->is_ssd) {
        printf(" SSD Destruction Methods (NIST approved):\n");
        printf(" Shredding: Particles ≤ 2mm\n");
        printf(" Pulverizing: Complete particle destruction\n");
        printf(" Incineration: Temperature > 1000°C\n");
        printf(" Chemical dissolution: HF acid treatment\n");
        printf(" Degaussing: NOT effective for flash memory\n");
    } else {
        printf("HDD Destruction Methods (NIST approved):\n");
        printf("Shredding: Particles ≤ 2mm\n");
        printf("Degaussing: Field strength > 1.5x coercivity\n");
        printf("Pulverizing: Complete physical destruction\n");
        printf("Incineration: Complete material destruction\n");
    }

    printf("Certified destruction facilities:\n");
    printf("NAID AAA Certified facilities\n");
    printf("NSA/CSS approved destruction equipment\n");
    printf("DoD 5220.22-M compliant services\n");

    printf("Required documentation:\n");
    printf("Chain of custody records\n");
    printf("Certificate of destruction\n");
    printf("Photographic evidence\n");
    printf("Weight certificates (shredding)\n");

    return 0;
}

// Generate NIST certificate
int generate_nist_certificate(ata_device_info_t* info, nist_sanitization_level_t level) {
    time_t now = time(NULL);
    char cert_filename[256];
    char* device_basename = strrchr(info->device_path, '/');
    device_basename = device_basename ? device_basename + 1 : info->device_path;

    snprintf(cert_filename, sizeof(cert_filename),
             "NIST_800-88_ATA_%s_Certificate_%ld.txt", device_basename, now);

    FILE* cert = fopen(cert_filename, "w");
    if (!cert) {
        printf("Failed to create certificate file\n");
        return -1;
    }

    fprintf(cert, "NIST SP 800-88 Rev. 1 SANITIZATION CERTIFICATE\n");
    fprintf(cert, "ATA DEVICE SANITIZATION\n");
    fprintf(cert, "===============================================\n\n");
    fprintf(cert, "Certificate Generated: %s", ctime(&now));
    fprintf(cert, "Sanitization Method: NIST %s\n",
            level == NIST_CLEAR ? "CLEAR" :
            level == NIST_PURGE ? "PURGE" : "DESTROY");
    fprintf(cert, "\nDevice Information:\n");
    fprintf(cert, "Device Path: %s\n", info->device_path);
    fprintf(cert, "Model: %s\n", info->model);
    fprintf(cert, "Serial Number: %s\n", info->serial);
    fprintf(cert, "Firmware: %s\n", info->firmware);
    fprintf(cert, "Device Type: %s\n", info->is_ssd ? "SSD (Flash)" : "HDD (Magnetic)");
    fprintf(cert, "Capacity: %llu sectors (%.2f GB)\n", (unsigned long long)info->capacity_sectors, (double)info->capacity_bytes / (1000*1000*1000));
    fprintf(cert, "\nATA Capabilities Used:\n");
    fprintf(cert, "Security Erase: %s\n", info->supports_security_erase ? "Supported" : "Not Supported");
    fprintf(cert, "SANITIZE Commands: %s\n", info->supports_sanitize ? "Supported" : "Not Supported");
    fprintf(cert, "Cryptographic Erase: %s\n", info->supports_crypto_erase ? "Supported" : "Not Supported");

    fprintf(cert, "\nCompliance Statement:\n");
    fprintf(cert, "This sanitization was performed in accordance with\n");
    fprintf(cert, "NIST SP 800-88 Rev. 1 'Guidelines for Media Sanitization'\n");
    fprintf(cert, "using ATA-specific hardware commands.\n\n");

    fprintf(cert, "Operator: %s\n", getenv("USER") ? getenv("USER") : "Unknown");
    fprintf(cert, "System: %s\n", getenv("HOSTNAME") ? getenv("HOSTNAME") : "Unknown");

    fclose(cert);

    printf("NIST certificate generated: %s\n", cert_filename);
    return 0;
}
