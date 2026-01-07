#!/bin/bash
# test_update.sh - Stage a test firmware update and trigger fwmgr
#
# Usage: ./test_update.sh /dev/ttyACM0 [firmware.bin]
#
# This script:
# 1. Creates a LittleFS image with firmware.bin
# 2. Flashes it to the staging partition
# 3. Sets NVS flags to trigger update
# 4. Resets device to run fwmgr

set -e

PORT="${1:-/dev/ttyACM0}"
FIRMWARE="${2:-build/ant-nexus-fwmgr.bin}"  # Default: update to same firmware
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
WORK_DIR="$SCRIPT_DIR/build/test_staging"

# ESP-IDF python env
PYTHON="$HOME/.espressif/python_env/idf5.4_py3.12_env/bin/python"
ESPTOOL="$PYTHON -m esptool"
PARTTOOL="$PYTHON $HOME/esp/esp-idf/components/partition_table/parttool.py"

echo "=== fwmgr Update Test ==="
echo "Port: $PORT"
echo "Firmware: $FIRMWARE"

# Check firmware exists
if [[ ! -f "$FIRMWARE" ]]; then
    echo "Error: Firmware not found: $FIRMWARE"
    exit 1
fi

# Create work directory
mkdir -p "$WORK_DIR/staging"

# Copy firmware to staging directory
cp "$FIRMWARE" "$WORK_DIR/staging/firmware.bin"
FW_SIZE=$(stat -c%s "$FIRMWARE")
FW_HASH=$(sha256sum "$FIRMWARE" | cut -d' ' -f1)

echo "Firmware size: $FW_SIZE bytes"
echo "Firmware hash: $FW_HASH"

# Create LittleFS image (1.5MB = 0x170000 = staging partition size)
echo ""
echo "=== Creating LittleFS image ==="
$PYTHON -m pip install littlefs-python --quiet 2>/dev/null || true

$PYTHON << EOF
import littlefs

# Match partition size: 0x170000 = 1507328 bytes
# Block size 4096, block count = 1507328 / 4096 = 368
# CRITICAL: Must match ESP-IDF sdkconfig LittleFS settings exactly!
fs = littlefs.LittleFS(
    block_size=4096,
    block_count=368,
    read_size=128,       # CONFIG_LITTLEFS_READ_SIZE
    prog_size=128,       # CONFIG_LITTLEFS_WRITE_SIZE
    cache_size=512,      # CONFIG_LITTLEFS_CACHE_SIZE
    lookahead_size=128,  # CONFIG_LITTLEFS_LOOKAHEAD_SIZE
    name_max=63,         # CONFIG_LITTLEFS_OBJ_NAME_LEN - 1
)

# Write firmware file
with open("$WORK_DIR/staging/firmware.bin", "rb") as f:
    data = f.read()

with fs.open("/firmware.bin", "wb") as f:
    f.write(data)

# Save image
with open("$WORK_DIR/staging.bin", "wb") as f:
    f.write(fs.context.buffer)

print(f"Created LittleFS image: $WORK_DIR/staging.bin")
print(f"  block_size=4096, block_count=368")
print(f"  read_size=128, prog_size=128, lookahead_size=128")
EOF

# Create NVS CSV
echo ""
echo "=== Creating NVS data ==="
cat > "$WORK_DIR/nvs_data.csv" << EOF
key,type,encoding,value
fwmgr,namespace,,
update_rdy,data,u8,1
fw_size,data,u32,$FW_SIZE
fw_hash,data,hex2bin,$FW_HASH
rb_count,data,u8,0
EOF

# Generate NVS partition binary
$PYTHON "$HOME/esp/esp-idf/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py" \
    generate "$WORK_DIR/nvs_data.csv" "$WORK_DIR/nvs.bin" 0x6000

echo ""
echo "=== Flashing staging partition ==="
$ESPTOOL --chip esp32s3 -p $PORT write_flash 0x342000 "$WORK_DIR/staging.bin"

echo ""
echo "=== Flashing NVS partition ==="
$ESPTOOL --chip esp32s3 -p $PORT write_flash 0x9000 "$WORK_DIR/nvs.bin"

echo ""
echo "=== Resetting device ==="
$ESPTOOL --chip esp32s3 -p $PORT run

echo ""
echo "=== Done! Monitor with: ==="
echo "stty -F $PORT 115200 raw -echo && cat $PORT"
