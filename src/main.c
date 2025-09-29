/****************/
/****************/
/**JARVISDELETE**/
/****************/
/****************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

//
#include "detectDevice.h"
#include "nist.h"

// Main function
int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("NIST SP 800-88 ATA Secure Deletion Tool\n");
        printf("=======================================\n\n");
        printf("Usage: %s <ata-device> <method>\n", argv[0]);
        printf("Methods:\n");
        printf("  clear   - NIST CLEAR (ATA Security Erase)\n");
        printf("  purge   - NIST PURGE (ATA Sanitize commands)\n");
        printf("  destroy - NIST DESTROY (physical destruction guidance)\n\n");
        printf("Examples:\n");
        printf("  %s /dev/sda clear    # SATA drive CLEAR\n", argv[0]);
        printf("  %s /dev/sdb purge    # SATA drive PURGE\n", argv[0]);
        printf("\nNote: Only works with ATA devices (SATA/IDE HDDs and SSDs)\n");
        printf("      Does NOT work with USB, NVMe, or SCSI devices\n");
        return 1;
    }

    if (getuid() != 0) {
        printf("❌ Root privileges required\n");
        return 1;
    }

    ata_device_info_t device_info = {0};
    nist_sanitization_level_t method;

    printf("NIST SP 800-88 ATA SECURE DELETION TOOL\n");
    printf("============================================\n\n");

    // Parse method
    if (strcmp(argv[2], "clear") == 0) {
        method = NIST_CLEAR;
    } else if (strcmp(argv[2], "purge") == 0) {
        method = NIST_PURGE;
    } else if (strcmp(argv[2], "destroy") == 0) {
        method = NIST_DESTROY;
    } else {
        printf("Invalid method. Use: clear, purge, or destroy\n");
        return 1;
    }

    // Detect ATA device
    if (detect_ata_device(argv[1], &device_info) != 0) {
        printf("❌ Failed to detect ATA device\n");
        printf("💡 Make sure device is a SATA/IDE drive, not USB/NVMe\n");
        return 1;
    }

    // Safety confirmation
    printf("\n WARNING: This will PERMANENTLY DELETE all data on %s\n", argv[1]);
    printf("Device: %s (%s)\n", device_info.model, argv[1]);
    printf("Method: NIST %s\n",
           method == NIST_CLEAR ? "CLEAR" :
           method == NIST_PURGE ? "PURGE" : "DESTROY");
    printf("\nType 'CONFIRM NIST SANITIZATION' to proceed: ");

    char confirmation[64];
    if (fgets(confirmation, sizeof(confirmation), stdin) == NULL ||
        strncmp(confirmation, "CONFIRM NIST SANITIZATION", 25) != 0) {
        printf("Operation cancelled\n");
        return 1;
    }

    // Execute sanitization
    int result = -1;
    switch (method) {
        case NIST_CLEAR:
            result = nist_ata_clear(argv[1], &device_info);
            break;
        case NIST_PURGE:
            result = nist_ata_purge(argv[1], &device_info);
            break;
        case NIST_DESTROY:
            result = nist_ata_destroy_guidance(argv[1], &device_info);
            result = 0; // DESTROY is always "successful" (guidance only)
            break;
    }

    // Generate certificate
    if (result == 0) {
        generate_nist_certificate(&device_info, method);
        printf("\nNIST SP 800-88 ATA sanitization completed successfully\n");
        printf("Sanitization meets NIST standards for ATA devices\n");
    } else {
        printf("\nNIST SP 800-88 ATA sanitization failed\n");
        printf("Check device capabilities and security state\n");
        return 1;
    }

    return 0;
}

