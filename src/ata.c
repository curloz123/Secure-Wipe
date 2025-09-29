#include <stdio.h>
#include <memory.h>
#include <fcntl.h>          
#include <sys/ioctl.h>
#include <unistd.h>
#include <scsi/sg.h>
#include <errno.h>
#include "ata.h"

// ATA IDENTIFY DEVICE command
int ata_identify_device(const char* device, unsigned char* identify_data) {
    int fd;
    struct sg_io_hdr sg_hdr;
    unsigned char cdb[16];
    unsigned char sense[32];

    fd = open(device, O_RDWR);
    if (fd < 0) {
        printf("Cannot open ATA device: %s (%s)\n", device, strerror(errno));
        return -1;
    }

    // Clear buffers
    memset(&sg_hdr, 0, sizeof(sg_hdr));
    memset(cdb, 0, sizeof(cdb));
    memset(sense, 0, sizeof(sense));
    memset(identify_data, 0, 512);

    // Setup ATA PASS-THROUGH (16) for IDENTIFY DEVICE
    cdb[0] = 0x85;          // ATA PASS-THROUGH (16)
    cdb[1] = 0x08;          // PIO Data-In
    cdb[2] = 0x0e;          // Off_line=0, CK_COND=1, T_DIR=1, BYT_BLOK=1, T_LENGTH=10
    cdb[3] = 0x00;          // Features (15:8)
    cdb[4] = 0x01;          // Sector Count (7:0) - transfer 1 sector
    cdb[5] = 0x00;          // Sector Count (15:8)
    cdb[6] = 0x00;          // LBA (7:0)
    cdb[7] = 0x00;          // LBA (15:8)
    cdb[8] = 0x00;          // LBA (23:16)
    cdb[9] = 0x00;          // LBA (31:24)
    cdb[10] = 0x00;         // LBA (39:32)
    cdb[11] = 0x00;         // LBA (47:40)
    cdb[12] = 0x00;         // Device
    cdb[13] = 0xec;         // Command = IDENTIFY DEVICE
    cdb[14] = 0x00;         // Control
    cdb[15] = 0x00;

    // Setup SG_IO header
    sg_hdr.interface_id = 'S';
    sg_hdr.dxfer_direction = SG_DXFER_FROM_DEV;
    sg_hdr.cmd_len = 16;
    sg_hdr.mx_sb_len = sizeof(sense);
    sg_hdr.dxfer_len = 512;
    sg_hdr.dxferp = identify_data;
    sg_hdr.cmdp = cdb;
    sg_hdr.sbp = sense;
    sg_hdr.timeout = 10000;
    sg_hdr.flags = 0;

    if (ioctl(fd, SG_IO, &sg_hdr) != 0) {
        printf("ATA IDENTIFY command failed: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    if (sg_hdr.status != 0) {
        printf("ATA IDENTIFY returned error status: 0x%02x\n", sg_hdr.status);
        printf("This may not be an ATA device, or device is not accessible\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}


// ATA SECURITY SET PASSWORD command
int ata_security_set_password(const char* device, const char* password) {
    int fd;
    struct sg_io_hdr sg_hdr;
    unsigned char cdb[16];
    unsigned char sense[32];
    unsigned char password_data[512];

    fd = open(device, O_RDWR);
    if (fd < 0) return -1;

    printf("Setting ATA security password...\n");

    // Prepare password data (512 bytes)
    memset(password_data, 0, sizeof(password_data));
    password_data[0] = 0x00; // User password
    strncpy((char*)&password_data[2], password, 32); // Password max 32 chars

    // Setup command
    memset(&sg_hdr, 0, sizeof(sg_hdr));
    memset(cdb, 0, sizeof(cdb));

    cdb[0] = 0x85;          // ATA PASS-THROUGH (16)
    cdb[1] = 0x0a;          // PIO Data-Out
    cdb[2] = 0x06;          // BYT_BLOK=0, T_LENGTH=01, T_DIR=0
    cdb[4] = 0x01;          // Sector count
    cdb[13] = 0xf1;         // SECURITY SET PASSWORD

    sg_hdr.interface_id = 'S';
    sg_hdr.dxfer_direction = SG_DXFER_TO_DEV;
    sg_hdr.cmd_len = 16;
    sg_hdr.mx_sb_len = sizeof(sense);
    sg_hdr.dxfer_len = 512;
    sg_hdr.dxferp = password_data;
    sg_hdr.cmdp = cdb;
    sg_hdr.sbp = sense;
    sg_hdr.timeout = 30000;

    if (ioctl(fd, SG_IO, &sg_hdr) != 0 || sg_hdr.status != 0) {
        printf("Failed to set security password\n");
        close(fd);
        return -1;
    }

    close(fd);
    printf("Security password set successfully\n");
    return 0;
}


// ATA SECURITY ERASE UNIT command
int ata_security_erase_unit(const char* device, const char* password) {
    int fd;
    struct sg_io_hdr sg_hdr;
    unsigned char cdb[16];
    unsigned char sense[32];
    unsigned char password_data[512];

    fd = open(device, O_RDWR);
    if (fd < 0) return -1;

    printf("Executing ATA SECURITY ERASE UNIT...\n");
    printf("This may take several hours for large drives...\n");

    // Prepare password data
    memset(password_data, 0, sizeof(password_data));
    password_data[0] = 0x00; // User password
    strncpy((char*)&password_data[2], password, 32);

    // Setup command
    memset(&sg_hdr, 0, sizeof(sg_hdr));
    memset(cdb, 0, sizeof(cdb));

    cdb[0] = 0x85;          // ATA PASS-THROUGH (16)
    cdb[1] = 0x0a;          // PIO Data-Out
    cdb[2] = 0x06;          // BYT_BLOK=0, T_LENGTH=01, T_DIR=0
    cdb[4] = 0x01;          // Sector count
    cdb[13] = 0xf2;         // SECURITY ERASE UNIT

    sg_hdr.interface_id = 'S';
    sg_hdr.dxfer_direction = SG_DXFER_TO_DEV;
    sg_hdr.cmd_len = 16;
    sg_hdr.mx_sb_len = sizeof(sense);
    sg_hdr.dxfer_len = 512;
    sg_hdr.dxferp = password_data;
    sg_hdr.cmdp = cdb;
    sg_hdr.sbp = sense;
    sg_hdr.timeout = 14400000; // 4 hour timeout

    if (ioctl(fd, SG_IO, &sg_hdr) != 0 || sg_hdr.status != 0) {
        printf("SECURITY ERASE UNIT command failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    printf("ATA SECURITY ERASE UNIT completed successfully\n");
    return 0;
}


// ATA SANITIZE BLOCK ERASE command
int ata_sanitize_block_erase(const char* device) {
    int fd;
    struct sg_io_hdr sg_hdr;
    unsigned char cdb[16];
    unsigned char sense[32];

    fd = open(device, O_RDWR);
    if (fd < 0) return -1;

    printf("Executing ATA SANITIZE BLOCK ERASE...\n");
    printf("This operation may take several hours...\n");

    memset(&sg_hdr, 0, sizeof(sg_hdr));
    memset(cdb, 0, sizeof(cdb));

    cdb[0] = 0x85;          // ATA PASS-THROUGH (16)
    cdb[1] = 0x06;          // Non-data command
    cdb[3] = 0x00;          // BLOCK ERASE (sanitize feature)
    cdb[13] = 0xb4;         // SANITIZE DEVICE

    sg_hdr.interface_id = 'S';
    sg_hdr.dxfer_direction = SG_DXFER_NONE;
    sg_hdr.cmd_len = 16;
    sg_hdr.mx_sb_len = sizeof(sense);
    sg_hdr.cmdp = cdb;
    sg_hdr.sbp = sense;
    sg_hdr.timeout = 14400000; // 4 hour timeout

    if (ioctl(fd, SG_IO, &sg_hdr) != 0 || sg_hdr.status != 0) {
        printf("❌ SANITIZE BLOCK ERASE failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    printf("ATA SANITIZE BLOCK ERASE completed successfully\n");
    return 0;
}


// ATA SANITIZE CRYPTO SCRAMBLE command
int ata_sanitize_crypto_scramble(const char* device) {
    int fd;
    struct sg_io_hdr sg_hdr;
    unsigned char cdb[16];
    unsigned char sense[32];

    fd = open(device, O_RDWR);
    if (fd < 0) return -1;

    printf("Executing ATA SANITIZE CRYPTO SCRAMBLE...\n");
    printf("Cryptographic erase - should complete in seconds...\n");

    memset(&sg_hdr, 0, sizeof(sg_hdr));
    memset(cdb, 0, sizeof(cdb));

    cdb[0] = 0x85;          // ATA PASS-THROUGH 
    cdb[1] = 0x06;          // Non-data command
    cdb[3] = 0x02;          // CRYPTO SCRAMBLE 
    cdb[13] = 0xb4;         // SANITIZE DEVICE

    sg_hdr.interface_id = 'S';
    sg_hdr.dxfer_direction = SG_DXFER_NONE;
    sg_hdr.cmd_len = 16;
    sg_hdr.mx_sb_len = sizeof(sense);
    sg_hdr.cmdp = cdb;
    sg_hdr.sbp = sense;
    sg_hdr.timeout = 300000; 

    if (ioctl(fd, SG_IO, &sg_hdr) != 0 || sg_hdr.status != 0) {
        printf("SANITIZE CRYPTO SCRAMBLE failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    printf("ATA SANITIZE CRYPTO SCRAMBLE completed successfully\n");
    return 0;
}
