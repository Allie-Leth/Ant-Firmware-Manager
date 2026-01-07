# HAL Component CMakeLists.txt
# Platform selection via Kconfig
#
# HAL abstracts hardware-specific ESP-IDF APIs (NVS, partitions, OTA)
# Application code uses FreeRTOS APIs directly

# Common source (error string conversion)
set(HAL_COMMON_SRCS "hal_common.c")

# Determine HAL sources based on platform
# Note: During early CMake phase, CONFIG_* may not be set yet
# Use IDF_TARGET directly (set early) or check CONFIG_HAL_PLATFORM_MOCK
# Default to MOCK for linux target, ESP32 for embedded targets
if(CONFIG_HAL_PLATFORM_MOCK OR IDF_TARGET STREQUAL "linux")
    # Mock HAL for unit testing
    set(HAL_SRCS
        ${HAL_COMMON_SRCS}
        "mock/hal_nvs_mock.c"
        "mock/hal_storage_mock.c"
        "mock/hal_ota_mock.c"
        "mock/hal_watchdog_mock.c"
        "mock/hal_gpio_mock.c"
    )
    set(HAL_REQUIRES)
    set(HAL_INCLUDE_DIRS "include" "mock")
else()
    # ESP32 HAL for real hardware (default for esp32* targets)
    set(HAL_SRCS
        ${HAL_COMMON_SRCS}
        "esp32/hal_nvs_esp32.c"
        "esp32/hal_storage_esp32.c"
        "esp32/hal_ota_esp32.c"
        "esp32/hal_watchdog_esp32.c"
        "esp32/hal_gpio_esp32.c"
    )
    set(HAL_REQUIRES
        nvs_flash
        esp_partition
        app_update
        esp_system
        driver
    )
    set(HAL_INCLUDE_DIRS "include")
endif()

idf_component_register(
    SRCS ${HAL_SRCS}
    INCLUDE_DIRS ${HAL_INCLUDE_DIRS}
    REQUIRES ${HAL_REQUIRES}
)
