/**
 * @file hal_ota.h
 * @brief OTA partition management HAL interface
 *
 * Provides platform-independent access to OTA partitions for
 * reading, writing, and boot partition selection.
 */

#ifndef HAL_OTA_H
#define HAL_OTA_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/**
 * @brief OTA partition identifiers
 */
typedef enum {
    HAL_OTA_PARTITION_0 = 0,    /**< First OTA partition (ota_0) */
    HAL_OTA_PARTITION_1 = 1,    /**< Second OTA partition (ota_1) */
    HAL_OTA_PARTITION_FACTORY,  /**< Factory partition */
    HAL_OTA_PARTITION_UNKNOWN,  /**< Unknown/invalid partition */
} hal_ota_partition_t;

/**
 * @brief OTA partition information
 */
typedef struct {
    hal_ota_partition_t id;     /**< Partition identifier */
    uint32_t address;           /**< Flash address */
    uint32_t size;              /**< Partition size in bytes */
} hal_ota_partition_info_t;

/**
 * @brief OTA write handle (opaque)
 */
typedef void *hal_ota_handle_t;

/**
 * @brief OTA operations interface
 */
typedef struct {
    /**
     * @brief Initialize OTA subsystem
     * @return HAL_OK on success
     */
    hal_err_t (*init)(void);

    /**
     * @brief Get currently running partition
     * @param[out] partition Pointer to store partition ID
     * @return HAL_OK on success
     */
    hal_err_t (*get_running_partition)(hal_ota_partition_t *partition);

    /**
     * @brief Get boot partition (selected for next boot)
     * @param[out] partition Pointer to store partition ID
     * @return HAL_OK on success
     */
    hal_err_t (*get_boot_partition)(hal_ota_partition_t *partition);

    /**
     * @brief Get next available update partition
     *
     * Returns the OTA partition that should be written to.
     * Typically the one not currently running.
     *
     * @param[out] partition Pointer to store partition ID
     * @return HAL_OK on success
     */
    hal_err_t (*get_next_update_partition)(hal_ota_partition_t *partition);

    /**
     * @brief Get partition info
     * @param[in] partition Partition ID
     * @param[out] info Pointer to store partition info
     * @return HAL_OK on success
     */
    hal_err_t (*get_partition_info)(hal_ota_partition_t partition,
                                     hal_ota_partition_info_t *info);

    /**
     * @brief Read data from partition
     * @param[in] partition Partition ID
     * @param[in] offset Byte offset
     * @param[out] buf Buffer to read into
     * @param[in] len Number of bytes to read
     * @return HAL_OK on success
     */
    hal_err_t (*read_partition)(hal_ota_partition_t partition,
                                 size_t offset, uint8_t *buf, size_t len);

    /**
     * @brief Begin OTA write operation
     *
     * Erases the target partition and prepares for writing.
     *
     * @param[in] partition Target partition
     * @param[in] image_size Expected image size (or 0 if unknown)
     * @param[out] handle OTA handle for subsequent operations
     * @return HAL_OK on success
     */
    hal_err_t (*begin)(hal_ota_partition_t partition, size_t image_size,
                       hal_ota_handle_t *handle);

    /**
     * @brief Write data to OTA partition
     *
     * Must be called sequentially with contiguous data.
     *
     * @param[in] handle OTA handle from begin()
     * @param[in] data Data to write
     * @param[in] len Number of bytes to write
     * @return HAL_OK on success
     */
    hal_err_t (*write)(hal_ota_handle_t handle, const uint8_t *data, size_t len);

    /**
     * @brief End OTA write operation and verify image
     *
     * Finalizes the write and verifies the image header.
     *
     * @param[in] handle OTA handle from begin()
     * @return HAL_OK on success, HAL_ERR_INVALID_CRC on verification failure
     */
    hal_err_t (*end)(hal_ota_handle_t handle);

    /**
     * @brief Abort OTA write operation
     * @param[in] handle OTA handle from begin()
     * @return HAL_OK on success
     */
    hal_err_t (*abort)(hal_ota_handle_t handle);

    /**
     * @brief Set boot partition for next restart
     * @param[in] partition Partition to boot from
     * @return HAL_OK on success
     */
    hal_err_t (*set_boot_partition)(hal_ota_partition_t partition);

    /**
     * @brief Mark current app as valid (cancel pending rollback)
     *
     * Application must call this after successful boot to prevent
     * automatic rollback on next reset.
     *
     * @return HAL_OK on success
     */
    hal_err_t (*mark_valid)(void);

    /**
     * @brief Mark current app as invalid and trigger rollback
     *
     * This function does not return - it triggers immediate reboot.
     *
     * @return Does not return
     */
    hal_err_t (*mark_invalid_and_rollback)(void);

} hal_ota_ops_t;

/**
 * @brief Global OTA operations instance
 *
 * Platform-specific implementation selected at build time via Kconfig.
 */
extern const hal_ota_ops_t hal_ota;

#ifdef __cplusplus
}
#endif

#endif /* HAL_OTA_H */
