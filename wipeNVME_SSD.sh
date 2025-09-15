#!/bin/bash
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

#check if device isnt mounted
if [ ! -z "$(mount | grep $DEVICE)" ]; then
    echo "No, device is mounted"
    exit 1
fi

echo "Yes, device is not mounted"
echo ""

#just a final measure to check if device is nvme or not
if [[ "$DEVICE" != *"nvme"* ]]; then
    echo "WARNING-> device is not name as nvme0n1* or smthn like that, u sure its nvme??"
fi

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

if nvme sanitize "$DEVICE" --sanact=3 --ause --owpass=2; then
    sync
    echo "NVMe sanitization completed"
    end_time=$(date)

    echo ""
    echo "Started at $start_time"
    echo "Ended at $end_time"
    echo "Wipe Completed successfully"
    echo "$DEVICE has been securely wiped"
    exit 0
else 
    echo "sanitization failed :( ,trying way around"
    if nvme format "$DEVICE" --ses=2; then
        sync
        echo "NVMe format completed"
        end_time=$(date)

        echo ""
        echo "Started at $start_time"
        echo "Ended at $end_time"
        echo "Wipe Completed successfully"
        echo "$DEVICE has been securely wiped"
        exit 0
    else
        echo ""
        echo "ERROR: Wipe process failed"
        exit 1
    fi

fi






