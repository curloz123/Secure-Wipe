#ifndef ATA_H
#define ATA_H


// Device types for appropriate sanitization method selection
typedef enum {
    DEVICE_HDD_MAGNETIC = 1,
    DEVICE_SSD_FLASH = 2,
    DEVICE_UNKNOWN = 5
} device_type_t;


// ATA IDENTIFY DEVICE command
int ata_identify_device(const char* device, unsigned char* identify_data);


// ATA SECURITY SET PASSWORD command
int ata_security_set_password(const char* device, const char* password);


// ATA SECURITY ERASE UNIT command
int ata_security_erase_unit(const char* device, const char* password);


// ATA SANITIZE BLOCK ERASE command
int ata_sanitize_block_erase(const char* device);


// ATA SANITIZE CRYPTO SCRAMBLE command
int ata_sanitize_crypto_scramble(const char* device);


#endif
