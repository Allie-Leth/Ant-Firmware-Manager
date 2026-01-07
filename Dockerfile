# ant-nexus-fwmgr Dockerfile
# Multi-stage build for efficient caching in CI/CD
#
# Layer strategy:
#   1. Base IDF image (cached by Docker Hub)
#   2. Project dependencies (CMakeLists.txt, sdkconfig.defaults)
#   3. Source code (changes frequently)
#
# Build locally:
#   docker build -t ant-nexus-fwmgr .
#
# Build in CI:
#   docker build --cache-from registry/ant-nexus-fwmgr:cache -t ant-nexus-fwmgr .

ARG IDF_VERSION=v5.4.1

# =============================================================================
# Stage 1: Dependencies layer (cached when CMakeLists/sdkconfig don't change)
# =============================================================================
FROM espressif/idf:${IDF_VERSION} AS deps

WORKDIR /project

# Copy only files needed to resolve dependencies
COPY CMakeLists.txt sdkconfig.defaults partitions.csv ./
COPY main/CMakeLists.txt main/Kconfig.projbuild ./main/
COPY components/fwmgr_hal/CMakeLists.txt components/fwmgr_hal/Kconfig ./components/fwmgr_hal/
COPY components/fwmgr/CMakeLists.txt ./components/fwmgr/

# Create minimal source stubs to satisfy CMake
RUN mkdir -p main components/fwmgr_hal/include components/fwmgr_hal/esp32 components/fwmgr/include && \
    echo 'void app_main(void) {}' > main/app_main.c && \
    touch components/fwmgr_hal/hal_common.c && \
    touch components/fwmgr_hal/esp32/hal_nvs_esp32.c && \
    touch components/fwmgr_hal/esp32/hal_storage_esp32.c && \
    touch components/fwmgr_hal/esp32/hal_ota_esp32.c && \
    touch components/fwmgr_hal/esp32/hal_watchdog_esp32.c && \
    touch components/fwmgr_hal/esp32/hal_gpio_esp32.c && \
    touch components/fwmgr/fwmgr_state.c && \
    touch components/fwmgr/fwmgr_verify.c && \
    touch components/fwmgr/fwmgr_backup.c && \
    touch components/fwmgr/fwmgr_write.c

# Copy headers (needed for CMake to process)
COPY components/fwmgr_hal/include/ ./components/fwmgr_hal/include/
COPY components/fwmgr/include/ ./components/fwmgr/include/

# Run CMake configuration to cache dependencies
RUN . $IDF_PATH/export.sh && \
    idf.py set-target esp32s3 && \
    idf.py reconfigure

# =============================================================================
# Stage 2: Build layer (rebuilds when source changes)
# =============================================================================
FROM deps AS build

# Copy all source files
COPY main/ ./main/
COPY components/ ./components/

# Build the project
RUN . $IDF_PATH/export.sh && \
    idf.py build

# =============================================================================
# Stage 3: Artifacts (minimal output image)
# =============================================================================
FROM alpine:latest AS artifacts

WORKDIR /artifacts

COPY --from=build /project/build/ant-nexus-fwmgr.bin ./
COPY --from=build /project/build/bootloader/bootloader.bin ./bootloader.bin
COPY --from=build /project/build/partition_table/partition-table.bin ./partition-table.bin
COPY --from=build /project/build/flasher_args.json ./

# Create combined flash image
RUN apk add --no-cache python3 py3-pip && \
    pip3 install --break-system-packages esptool && \
    esptool.py --chip esp32s3 merge_bin -o factory-flash.bin \
        --flash_mode dio --flash_size 8MB \
        0x0 bootloader.bin \
        0x8000 partition-table.bin \
        0x10000 ant-nexus-fwmgr.bin && \
    rm -rf /root/.cache

# Default: just list artifacts
CMD ["ls", "-la"]
