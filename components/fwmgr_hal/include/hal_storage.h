/**
 * @file hal_storage.h
 * @brief Staging partition storage HAL interface (LittleFS)
 *
 * Provides platform-independent access to the staging partition
 * where application firmware writes downloaded firmware images.
 */

#ifndef HAL_STORAGE_H
#define HAL_STORAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/**
 * @brief Default staging partition label
 */
#define HAL_STORAGE_STAGING_LABEL   "staging"

/**
 * @brief Firmware file path in staging partition
 */
#define HAL_STORAGE_FW_PATH         "/staging/firmware.bin"

/**
 * @brief Storage operations interface
 */
typedef struct {
    /**
     * @brief Initialize storage subsystem and mount staging partition
     * @return HAL_OK on success
     */
    hal_err_t (*init)(void);

    /**
     * @brief Deinitialize storage and unmount partition
     * @return HAL_OK on success
     */
    hal_err_t (*deinit)(void);

    /**
     * @brief Read data from staged firmware
     * @param[out] buf Buffer to read into
     * @param[in] offset Byte offset in firmware file
     * @param[in] len Number of bytes to read
     * @return HAL_OK on success, HAL_ERR_IO on read error
     */
    hal_err_t (*read_staging)(uint8_t *buf, size_t offset, size_t len);

    /**
     * @brief Get size of staged firmware file
     * @param[out] size Pointer to store file size
     * @return HAL_OK on success, HAL_ERR_NOT_FOUND if file doesn't exist
     */
    hal_err_t (*get_staging_size)(size_t *size);

    /**
     * @brief Erase staged firmware file
     * @return HAL_OK on success
     */
    hal_err_t (*erase_staging)(void);

    /**
     * @brief Check if staging file exists
     * @return true if file exists and is readable
     */
    bool (*staging_exists)(void);

} hal_storage_ops_t;

/**
 * @brief Global storage operations instance
 *
 * Platform-specific implementation selected at build time via Kconfig.
 */
extern const hal_storage_ops_t hal_storage;

#ifdef __cplusplus
}
#endif

#endif /* HAL_STORAGE_H */
