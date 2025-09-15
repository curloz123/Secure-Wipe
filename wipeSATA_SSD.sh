#!/bin/bash

#remember that device may suspend, need to wake manually
#remember to remove that wipe security measure

#check if device parameter is provided
if [ "$#" -ne 1 ]; then
    echo "ERROR: No Device specified"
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
echo "Performing wipe on $DEVICE"

if hdparm --user-master u --security-set-pass SecureErase "$DEVICE"; then
    if hdparm --user-master u --security-erase SecureErase "$DEVICE"; then
        end_time=$(date)
        sync
        echo ""
        echo "Ended at $end_time"
        echo "Wipe Completed successfully"
        echo "$DEVICE has been securely wiped"
        exit 0
    else
        echo ""
        echo "could not securely erase the drive :("
        exit 1
    fi
else
    echo ""
    echo "Could not set security password"
    exit 1
fi



