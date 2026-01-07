#!/bin/bash
# ant-nexus-fwmgr build script
# Uses Docker for reproducible builds

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Export UID/GID for container permissions (use different var names to avoid readonly UID)
export HOST_UID=$(id -u)
export HOST_GID=$(id -g)

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

usage() {
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  build       Build firmware (default)"
    echo "  clean       Clean build directory"
    echo "  menuconfig  Open menuconfig"
    echo "  size        Show size analysis"
    echo "  flash       Build and flash (requires connected device)"
    echo "  monitor     Open serial monitor"
    echo "  test        Run unit tests (host-based)"
    echo "  release     Build and package versioned release artifacts"
    echo "  shell       Open interactive shell in container"
    echo "  stage-test  Create test staging image (LittleFS + NVS)"
    echo "              Options: -f/--flash, -m/--monitor, /dev/*, *.bin"
    echo ""
}

docker_run() {
    docker compose run --rm idf "$@"
}

cmd_build() {
    echo -e "${GREEN}Building firmware...${NC}"
    docker_run idf.py set-target esp32s3
    docker_run idf.py build
    echo -e "${GREEN}Build complete!${NC}"
    docker_run idf.py size
}

cmd_clean() {
    echo -e "${YELLOW}Cleaning build directory...${NC}"
    docker_run idf.py fullclean
}

cmd_menuconfig() {
    docker compose run --rm -it idf idf.py menuconfig
}

cmd_size() {
    docker_run idf.py size
    docker_run idf.py size-components
}

cmd_flash() {
    local port="${1:-/dev/ttyUSB0}"

    if [ ! -e "$port" ]; then
        echo -e "${RED}Error: Serial port $port not found${NC}"
        echo "Available ports:"
        ls -la /dev/ttyUSB* /dev/ttyACM* 2>/dev/null || echo "  No USB serial ports found"
        exit 1
    fi

    echo -e "${GREEN}Building and flashing to $port...${NC}"
    # Flash from host using esptool (avoids container device passthrough complexity)
    docker_run idf.py build

    # Check if esptool is available on host
    if command -v esptool.py &> /dev/null; then
        esptool.py -p "$port" -b 460800 \
            --before default_reset --after hard_reset \
            write_flash --flash_mode dio --flash_size 8MB --flash_freq 80m \
            0x0 build/bootloader/bootloader.bin \
            0x8000 build/partition_table/partition-table.bin \
            0x10000 build/ant-nexus-fwmgr.bin
    else
        echo -e "${YELLOW}esptool.py not found on host, using container with device passthrough...${NC}"
        docker compose run --rm --device="$port" idf idf.py -p "$port" flash
    fi
}

cmd_monitor() {
    local port="${1:-/dev/ttyUSB0}"

    if [ ! -e "$port" ]; then
        echo -e "${RED}Error: Serial port $port not found${NC}"
        exit 1
    fi

    # Monitor from host (simpler than container passthrough)
    if command -v idf.py &> /dev/null; then
        idf.py -p "$port" monitor
    elif command -v minicom &> /dev/null; then
        minicom -D "$port" -b 115200
    elif command -v screen &> /dev/null; then
        screen "$port" 115200
    else
        echo -e "${YELLOW}No serial monitor found. Install minicom or screen.${NC}"
        docker compose run --rm -it --device="$port" idf idf.py -p "$port" monitor
    fi
}

cmd_test() {
    echo -e "${GREEN}Running unit tests...${NC}"
    # Unit tests run on Linux target (host-based)
    # Note: Linux target requires --preview flag in ESP-IDF 5.4
    docker compose run --rm \
        -w /project/test/unit \
        idf bash -c "idf.py --preview set-target linux && idf.py --preview build && ./build/fwmgr_unit_tests.elf"
}

cmd_release() {
    echo -e "${GREEN}Building release artifacts...${NC}"

    # Build first
    cmd_build

    # Extract version from sdkconfig
    if [ ! -f "build/config/sdkconfig.h" ]; then
        echo -e "${RED}Error: Build config not found. Run build first.${NC}"
        exit 1
    fi

    VERSION_MAJOR=$(grep '#define CONFIG_FWMGR_VERSION_MAJOR ' build/config/sdkconfig.h | awk '{print $3}')
    VERSION_MINOR=$(grep '#define CONFIG_FWMGR_VERSION_MINOR ' build/config/sdkconfig.h | awk '{print $3}')
    VERSION_PATCH=$(grep '#define CONFIG_FWMGR_VERSION_PATCH ' build/config/sdkconfig.h | awk '{print $3}')
    DEVICE_TYPE=$(grep '#define CONFIG_FWMGR_DEVICE_TYPE ' build/config/sdkconfig.h | sed 's/.*"\(.*\)"/\1/')

    VERSION="${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_PATCH}"
    RELEASE_DIR="release/${VERSION}"

    echo -e "${GREEN}Packaging version ${VERSION} for ${DEVICE_TYPE}...${NC}"

    # Create release directory
    mkdir -p "${RELEASE_DIR}"

    # Copy artifacts
    cp build/ant-nexus-fwmgr.bin "${RELEASE_DIR}/firmware.bin"
    cp build/bootloader/bootloader.bin "${RELEASE_DIR}/"
    cp build/partition_table/partition-table.bin "${RELEASE_DIR}/"

    # Calculate SHA-256
    CHECKSUM=$(sha256sum "${RELEASE_DIR}/firmware.bin" | awk '{print $1}')
    FILE_SIZE=$(stat -c%s "${RELEASE_DIR}/firmware.bin")

    # Create metadata JSON
    cat > "${RELEASE_DIR}/metadata.json" << EOF
{
    "project": "ant-nexus-fwmgr",
    "device_type": "${DEVICE_TYPE}",
    "version": "${VERSION}",
    "checksum": "${CHECKSUM}",
    "checksum_algo": "sha256",
    "file_size": ${FILE_SIZE},
    "release_date": "$(date -u +%Y-%m-%dT%H:%M:%SZ)",
    "channel": "stable",
    "mandatory": false
}
EOF

    # Create flash info for manual flashing
    cat > "${RELEASE_DIR}/flash_info.txt" << EOF
ant-nexus-fwmgr v${VERSION}
Device: ${DEVICE_TYPE}
Checksum (SHA-256): ${CHECKSUM}

Flash addresses (ESP32-S3, 8MB):
  bootloader.bin     -> 0x0
  partition-table.bin -> 0x8000
  firmware.bin       -> 0x10000

esptool command:
  esptool.py -p /dev/ttyUSB0 -b 460800 write_flash \\
    0x0 bootloader.bin \\
    0x8000 partition-table.bin \\
    0x10000 firmware.bin
EOF

    echo -e "${GREEN}Release artifacts created in ${RELEASE_DIR}/${NC}"
    echo "  firmware.bin       (${FILE_SIZE} bytes)"
    echo "  bootloader.bin"
    echo "  partition-table.bin"
    echo "  metadata.json"
    echo "  flash_info.txt"
    echo ""
    echo "Checksum: ${CHECKSUM}"
}

cmd_shell() {
    echo -e "${GREEN}Opening interactive shell...${NC}"
    docker compose run --rm -it idf bash
}

cmd_stage_test() {
    local firmware="build/ant-nexus-fwmgr.bin"
    local port="/dev/ttyACM0"
    local do_flash=false
    local do_monitor=false

    # Parse arguments
    for arg in "$@"; do
        case "$arg" in
            --flash) do_flash=true ;;
            --monitor) do_monitor=true ;;
            -*)
                # Handle chained short flags like -fm, -mf
                [[ "$arg" == *f* ]] && do_flash=true
                [[ "$arg" == *m* ]] && do_monitor=true
                ;;
            /dev/*) port="$arg" ;;
            *.bin) firmware="$arg" ;;
        esac
    done

    if [ ! -f "$firmware" ]; then
        echo -e "${RED}Error: Firmware not found: $firmware${NC}"
        echo "Run './build.sh build' first"
        exit 1
    fi

    echo -e "${GREEN}Creating test staging image...${NC}"

    # Calculate firmware metadata
    local fw_size=$(stat -c%s "$firmware")
    local fw_hash=$(sha256sum "$firmware" | cut -d' ' -f1)

    echo "Firmware: $firmware"
    echo "Size: $fw_size bytes"
    echo "Hash: $fw_hash"

    mkdir -p build/test_staging

    # Create raw staging image with header:
    #   Offset 0-3: Magic "FWST"
    #   Offset 4-7: Firmware size (little-endian)
    #   Offset 8+:  Firmware data
    echo -e "${GREEN}Creating raw staging image...${NC}"

    # Write 8-byte header + firmware data
    {
        # Magic: "FWST"
        printf 'FWST'
        # Size as 4 bytes little-endian
        printf "\\x$(printf '%02x' $((fw_size & 0xFF)))"
        printf "\\x$(printf '%02x' $(((fw_size >> 8) & 0xFF)))"
        printf "\\x$(printf '%02x' $(((fw_size >> 16) & 0xFF)))"
        printf "\\x$(printf '%02x' $(((fw_size >> 24) & 0xFF)))"
        # Firmware data
        cat "$firmware"
    } > build/test_staging/staging.bin

    local staging_size=$(stat -c%s build/test_staging/staging.bin)
    echo "Created staging.bin ($staging_size bytes = 8 header + $fw_size firmware)"

    # Verify header
    echo "Header bytes: $(xxd -l 8 build/test_staging/staging.bin | head -1)"

    # Create NVS partition inside container
    echo -e "${GREEN}Creating NVS partition...${NC}"
    cat > build/test_staging/nvs_data.csv << EOF
key,type,encoding,value
fwmgr,namespace,,
update_rdy,data,u8,1
fw_size,data,u32,$fw_size
fw_hash,data,hex2bin,$fw_hash
rb_count,data,u8,0
EOF

    docker_run bash -c 'python3 $IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py \
        generate build/test_staging/nvs_data.csv build/test_staging/nvs.bin 0x6000'

    echo ""
    echo -e "${GREEN}Test staging files created in build/test_staging/:${NC}"
    ls -la build/test_staging/

    # Flash if requested
    if [ "$do_flash" = true ]; then
        echo -e "${GREEN}Flashing to $port...${NC}"
        local esptool="python3 -m esptool"
        # Try ESP-IDF python env if available
        if [ -f "$HOME/.espressif/python_env/idf5.4_py3.12_env/bin/python" ]; then
            esptool="$HOME/.espressif/python_env/idf5.4_py3.12_env/bin/python -m esptool"
        fi
        $esptool --chip esp32s3 -p "$port" write_flash \
            0x342000 build/test_staging/staging.bin \
            0x9000 build/test_staging/nvs.bin
        $esptool --chip esp32s3 -p "$port" run
        echo ""
        if [ "$do_monitor" = true ]; then
            echo -e "${GREEN}Monitoring $port (Ctrl+C to exit)...${NC}"
            stty -F "$port" 115200 raw -echo
            cat "$port"
        else
            echo -e "${GREEN}Done! Monitor with:${NC}"
            echo "  stty -F $port 115200 raw -echo && cat $port"
        fi
    elif [ "$do_monitor" = true ]; then
        echo -e "${GREEN}Monitoring $port (Ctrl+C to exit)...${NC}"
        stty -F "$port" 115200 raw -echo
        cat "$port"
    else
        echo -e "${GREEN}To flash and test:${NC}"
        echo "  ./build.sh stage-test --flash"
        echo "  # or manually:"
        echo "  esptool.py --chip esp32s3 -p $port write_flash 0x342000 build/test_staging/staging.bin"
        echo "  esptool.py --chip esp32s3 -p $port write_flash 0x9000 build/test_staging/nvs.bin"
        echo "  esptool.py --chip esp32s3 -p $port run"
    fi
}

# Parse command
case "${1:-build}" in
    build)
        cmd_build
        ;;
    clean)
        cmd_clean
        ;;
    menuconfig)
        cmd_menuconfig
        ;;
    size)
        cmd_size
        ;;
    flash)
        cmd_flash "$2"
        ;;
    monitor)
        cmd_monitor "$2"
        ;;
    test)
        cmd_test
        ;;
    release)
        cmd_release
        ;;
    shell)
        cmd_shell
        ;;
    stage-test)
        shift  # remove "stage-test" from args
        cmd_stage_test "$@"
        ;;
    -h|--help|help)
        usage
        ;;
    *)
        echo -e "${RED}Unknown command: $1${NC}"
        usage
        exit 1
        ;;
esac
