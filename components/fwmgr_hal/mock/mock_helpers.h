/**
 * @file mock_helpers.h
 * @brief Mock HAL test helpers
 *
 * Provides functions to configure mock behavior for unit testing.
 * Call reset functions in setUp() to ensure clean state between tests.
 */

#ifndef MOCK_HELPERS_H
#define MOCK_HELPERS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"
#include "hal_ota.h"

/*===========================================================================*/
/* NVS Mock Helpers                                                          */
/*===========================================================================*/

/**
 * @brief Reset all NVS mock state
 *
 * Call in setUp() to ensure clean state.
 */
void mock_nvs_reset(void);

/**
 * @brief Set error to return from next NVS operation
 *
 * Error is cleared after one operation.
 */
void mock_nvs_set_next_error(hal_err_t err);

/**
 * @brief Pre-populate NVS mock with u8 value
 */
void mock_nvs_preload_u8(const char *key, uint8_t value);

/**
 * @brief Pre-populate NVS mock with u32 value
 */
void mock_nvs_preload_u32(const char *key, uint32_t value);

/**
 * @brief Pre-populate NVS mock with string value
 */
void mock_nvs_preload_str(const char *key, const char *value);

/**
 * @brief Pre-populate NVS mock with blob value
 */
void mock_nvs_preload_blob(const char *key, const void *data, size_t len);

/**
 * @brief Check if key exists in mock NVS
 */
bool mock_nvs_key_exists(const char *key);

/*===========================================================================*/
/* Storage Mock Helpers                                                       */
/*===========================================================================*/

/**
 * @brief Reset all storage mock state
 */
void mock_storage_reset(void);

/**
 * @brief Set staged firmware data for mock
 *
 * Copies data into internal buffer.
 */
void mock_storage_set_firmware(const uint8_t *data, size_t len);

/**
 * @brief Set error to return from next storage operation
 */
void mock_storage_set_next_error(hal_err_t err);

/**
 * @brief Check if staging file exists in mock
 */
bool mock_storage_file_exists(void);

/*===========================================================================*/
/* OTA Mock Helpers                                                           */
/*===========================================================================*/

/**
 * @brief Reset all OTA mock state
 */
void mock_ota_reset(void);

/**
 * @brief Set current running partition
 */
void mock_ota_set_running_partition(hal_ota_partition_t partition);

/**
 * @brief Set partition info for a partition
 */
void mock_ota_set_partition_info(hal_ota_partition_t partition,
                                  uint32_t address, uint32_t size);

/**
 * @brief Get data written to OTA partition
 *
 * @param[out] len Pointer to store data length
 * @return Pointer to written data (valid until reset)
 */
const uint8_t *mock_ota_get_written_data(size_t *len);

/**
 * @brief Get target partition of last write operation
 */
hal_ota_partition_t mock_ota_get_write_target(void);

/**
 * @brief Set error to return from next OTA operation
 */
void mock_ota_set_next_error(hal_err_t err);

/**
 * @brief Check if boot partition was set
 */
bool mock_ota_boot_partition_set(void);

/**
 * @brief Get the boot partition that was set (test helper)
 */
hal_ota_partition_t mock_ota_get_set_boot_partition(void);

/*===========================================================================*/
/* Watchdog Mock Helpers                                                      */
/*===========================================================================*/

/**
 * @brief Reset watchdog mock state
 */
void mock_watchdog_reset(void);

/**
 * @brief Get feed count since last reset
 */
uint32_t mock_watchdog_get_feed_count(void);

/**
 * @brief Check if watchdog was initialized
 */
bool mock_watchdog_is_initialized(void);

/**
 * @brief Get configured timeout
 */
uint32_t mock_watchdog_get_timeout(void);

/*===========================================================================*/
/* GPIO Mock Helpers                                                          */
/*===========================================================================*/

/**
 * @brief Reset GPIO mock state
 */
void mock_gpio_reset(void);

/**
 * @brief Get current status LED state
 */
bool mock_gpio_get_status_led(void);

/**
 * @brief Get toggle count since last reset
 */
uint32_t mock_gpio_get_toggle_count(void);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_HELPERS_H */
