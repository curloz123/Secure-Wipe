#include <stdio.h>
#include <string.h>
#include "detectDevice.h"
#include "ata.h"


// Detect and analyze ATA device
int detect_ata_device(const char* device, ata_device_info_t* info) {
    unsigned char identify_data[512];

    printf("🔍 NIST 800-88: Detecting ATA device capabilities...\n");
    printf("Device: %s\n", device);

    // Execute ATA IDENTIFY DEVICE
    if (ata_identify_device(device, identify_data) != 0) {
        printf("❌ Failed to identify ATA device\n");
        printf("💡 Make sure this is a SATA/IDE drive, not USB/NVMe\n");
        return -1;
    }

    printf("✅ ATA device detected and responding\n\n");

    strcpy(info->device_path, device);

    // Extract model name 
    for (int i = 0; i < 40; i += 2) {
        info->model[i] = identify_data[54 + i + 1];
        info->model[i + 1] = identify_data[54 + i];
    }
    info->model[40] = '\0';

    // Extract serial number 
    for (int i = 0; i < 20; i += 2) {
        info->serial[i] = identify_data[20 + i + 1];
        info->serial[i + 1] = identify_data[20 + i];
    }
    info->serial[20] = '\0';

    // Extract firmware revision 
    for (int i = 0; i < 8; i += 2) {
        info->firmware[i] = identify_data[46 + i + 1];
        info->firmware[i + 1] = identify_data[46 + i];
    }
    info->firmware[8] = '\0';

    // Get capacity 
    info->capacity_sectors = *((uint64_t*)(identify_data + 200));
    info->capacity_bytes = info->capacity_sectors * 512;

    // Check if SSD or HDD 
    uint16_t rotation_rate = *((uint16_t*)(identify_data + 434));
    if (rotation_rate == 0x0001) {
        info->is_ssd = 1;
        printf("Device Type: SSD (Solid State Drive)\n");
    } else if (rotation_rate >= 0x0401 && rotation_rate <= 0xfffe) {
        info->is_ssd = 0;
        printf("Device Type: HDD (Hard Disk Drive) - %d RPM\n", rotation_rate);
    } else {
        info->is_ssd = 0;  // Default to HDD if uncertain
        printf("Device Type: HDD (Hard Disk Drive)\n");
    }

    // Check security features 
    uint16_t security_status = *((uint16_t*)(identify_data + 256));
    info->supports_security_erase = (security_status & 0x0002) ? 1 : 0;
    info->security_frozen = (security_status & 0x0008) ? 1 : 0;

    // Check SANITIZE support 
    uint16_t sanitize_features = *((uint16_t*)(identify_data + 118));
    info->supports_sanitize = (sanitize_features & 0x1000) ? 1 : 0;

    // Check encryption support 
    uint16_t encryption_support = *((uint16_t*)(identify_data + 96));
    info->supports_crypto_erase = (encryption_support & 0x0010) ? 1 : 0;

    // Clean up strings 
    for (int i = strlen(info->model) - 1; i >= 0 && info->model[i] == ' '; i--) {
        info->model[i] = '\0';
    }
    for (int i = strlen(info->serial) - 1; i >= 0 && info->serial[i] == ' '; i--) {
        info->serial[i] = '\0';
    }
    for (int i = strlen(info->firmware) - 1; i >= 0 && info->firmware[i] == ' '; i--) {
        info->firmware[i] = '\0';
    }

    printf("Model: %s\n", info->model);
    printf("Serial: %s\n", info->serial);
    printf("Firmware: %s\n", info->firmware);
    printf("Capacity: %llu sectors (%.2f GB)\n",
           (unsigned long long)info->capacity_sectors,
           (double)info->capacity_bytes / (1000*1000*1000));
    printf("Security Erase: %s\n", info->supports_security_erase ? "✅ Supported" : "❌ Not Supported");
    printf("SANITIZE Commands: %s\n", info->supports_sanitize ? "✅ Supported" : "❌ Not Supported");
    printf("Crypto Erase: %s\n", info->supports_crypto_erase ? "✅ Supported" : "❌ Not Supported");
    printf("Security State: %s\n", info->security_frozen ? "🔒 FROZEN" : "🔓 Not Frozen");

    if (info->security_frozen) {
        printf(" WARNING: Security is FROZEN\n");
        printf("To unfreeze: Hot-plug the drive or suspend/resume system\n");
        printf("Security commands will fail while frozen\n");
    }

    return 0;
}
