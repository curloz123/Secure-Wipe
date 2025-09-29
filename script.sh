#!/bin/bash

#remember that device may suspend, need to wake manually
#remember to remove that wipe security measure

#check if device parameter is provided
if [ "$#" -le 2 ]; then
    echo "ERROR: Insufficient parameters provided"
    exit 1
fi

DEVICE=$1

#check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "ERROR: script not ran as root"
    exit 1
fi

#verify device exists and is a block device
if [ ! -b "$DEVICE"  ]; then
    echo "ERROR: $DEVICE is not a valid block device"
    exit 1
fi

#get device info
echo "=== Device Info ==="
echo "Device: $DEVICE"
lsblk $DEVICE
echo ""

#SATA SSD SPECIFIC!!
#check if drive is frozen or not
if hdparm -I "$DEVICE" | grep -q frozen; then
    echo "Drive is frozen, why didnt you hot plug it you idiot"
    echo "trying way around method"
    echo -n mem > /sys/power/state
    if hdparm -I "$DEVICE" | grep -q frozen; then
        echo "well, seems like way around wasnt good enough, last sort, just hot plug it, you idiot"
        exit 1
    fi
fi

#check if device isnt mounted
if [ ! -z "$(mount | grep $DEVICE)" ]; then
    echo "No, device is mounted"
    exit 1
fi

echo "Yes, device is not mounted"
echo ""

#checking whether if user has changed is mind or not
read -p "Type 'wipe' to confirm (case sensitive): " confirmation
if [ "$confirmation" != "wipe" ]; then
    echo "Operation cancelled by user"
    exit 0
fi

#starting the process
echo ""
echo "Starting secure wipe of Device: $DEVICE"
echo "This may take quite a time depending on drive size, just go make and grab a coffee"
echo ""

start_time=$(date)
echo "Started at: $start_time"
echo "Performing secure erase on $DEVICE"

# Secure erase process
if ./jd "$DEVICE $2"; then
    echo "Hardware secure erase completed successfully"
    
    # Ask user if they want to set up LUKS encryption
    echo ""
    read -p "Set up LUKS encryption on the wiped drive? (y/N): " setup_luks
    
    if [ "$setup_luks" = "y" ] || [ "$setup_luks" = "Y" ]; then
        echo "Setting up LUKS encryption..."
        
        # Wipe partition table
        wipefs -a "$DEVICE"
        
        # Create new partition table and partition
        parted "$DEVICE" --script mklabel gpt
        parted "$DEVICE" --script mkpart primary 0% 100%
        
        # Wait for partition to be recognized
        sleep 2
        PARTITION="${DEVICE}1"
        
        # Check if we're doing automated setup or interactive
        read -p "Use random keyfile (a) or interactive password (i)? [a/i]: " key_method
        
        if [ "$key_method" = "a" ]; then
            # Generate random keyfile for automated setup
            KEYFILE="/tmp/luks_keyfile_$(date +%s)"
            dd if=/dev/urandom of="$KEYFILE" bs=1024 count=4 2>/dev/null
            
            echo "Setting up LUKS with keyfile..."
            if cryptsetup luksFormat "$PARTITION" "$KEYFILE" --batch-mode; then
                echo "LUKS encryption setup complete"
                echo "Keyfile stored at: $KEYFILE"
                echo "IMPORTANT: Save this keyfile securely - without it, data is unrecoverable"
                
                # Test opening the encrypted volume
                if cryptsetup luksOpen "$PARTITION" test_encrypted --key-file "$KEYFILE"; then
                    echo "Creating filesystem on encrypted volume..."
                    mkfs.ext4 /dev/mapper/test_encrypted
                    cryptsetup luksClose test_encrypted
                    echo "Encrypted drive ready for use"
                else
                    echo "ERROR: Could not open encrypted volume"
                fi
            else
                echo "ERROR: LUKS setup failed"
                rm -f "$KEYFILE"
            fi
        else
            # Interactive password setup
            echo "Setting up LUKS with password..."
            if cryptsetup luksFormat "$PARTITION"; then
                echo "LUKS encryption setup complete"
                
                # Test opening the encrypted volume
                echo "Testing encrypted volume..."
                if cryptsetup luksOpen "$PARTITION" test_encrypted; then
                    echo "Creating filesystem on encrypted volume..."
                    mkfs.ext4 /dev/mapper/test_encrypted
                    cryptsetup luksClose test_encrypted
                    echo "Encrypted drive ready for use"
                else
                    echo "ERROR: Could not open encrypted volume"
                fi
            else
                echo "ERROR: LUKS setup failed"
            fi
        fi
    else
        echo "Skipping LUKS encryption setup"
    fi
    
    end_time=$(date)
    sync
    echo ""
    echo "Ended at $end_time"
    echo "Process completed successfully"
    echo "$DEVICE has been securely wiped and optionally encrypted"
    exit 0
else
    echo ""
    echo "could not securely erase the drive :("
    exit 1
fi
