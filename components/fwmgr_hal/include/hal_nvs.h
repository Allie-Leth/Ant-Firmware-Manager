/**
 * @file hal_nvs.h
 * @brief NVS (Non-Volatile Storage) HAL interface
 *
 * Provides platform-independent NVS operations for firmware manager metadata.
 * Used for update coordination between application firmware and fwmgr.
 */

#ifndef HAL_NVS_H
#define HAL_NVS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/**
 * @brief NVS namespace for firmware manager
 */
#define HAL_NVS_NAMESPACE       "fwmgr"

/**
 * @brief NVS key definitions
 *
 * Protocol:
 * 1. App writes all metadata keys (fw_size, fw_hash, fw_version)
 * 2. App sets update_rdy = 1 last
 * 3. App reboots to factory partition
 * 4. fwmgr reads update_rdy, processes if set
 * 5. fwmgr clears update_rdy = 0 after successful write
 */
#define HAL_NVS_KEY_UPDATE_RDY  "update_rdy"    /**< uint8_t: 1 = update staged */
#define HAL_NVS_KEY_FW_SIZE     "fw_size"       /**< uint32_t: firmware size in bytes */
#define HAL_NVS_KEY_FW_HASH     "fw_hash"       /**< blob: 32 bytes SHA-256 */
#define HAL_NVS_KEY_FW_VERSION  "fw_version"    /**< string: semver for logging */
#define HAL_NVS_KEY_SIGNATURE   "fw_sig"        /**< blob: 64 bytes Ed25519 (future) */
#define HAL_NVS_KEY_RB_COUNT    "rb_count"      /**< uint8_t: consecutive rollback count */

/**
 * @brief NVS operations interface
 */
typedef struct {
    /**
     * @brief Initialize NVS subsystem
     * @return HAL_OK on success
     */
    hal_err_t (*init)(void);

    /**
     * @brief Deinitialize NVS subsystem
     * @return HAL_OK on success
     */
    hal_err_t (*deinit)(void);

    /**
     * @brief Read uint8_t value from NVS
     * @param[in] key Key name (max 15 chars)
     * @param[out] value Pointer to store value
     * @return HAL_OK on success, HAL_ERR_NOT_FOUND if key doesn't exist
     */
    hal_err_t (*get_u8)(const char *key, uint8_t *value);

    /**
     * @brief Write uint8_t value to NVS
     * @param[in] key Key name
     * @param[in] value Value to store
     * @return HAL_OK on success
     */
    hal_err_t (*set_u8)(const char *key, uint8_t value);

    /**
     * @brief Read uint32_t value from NVS
     * @param[in] key Key name
     * @param[out] value Pointer to store value
     * @return HAL_OK on success
     */
    hal_err_t (*get_u32)(const char *key, uint32_t *value);

    /**
     * @brief Write uint32_t value to NVS
     * @param[in] key Key name
     * @param[in] value Value to store
     * @return HAL_OK on success
     */
    hal_err_t (*set_u32)(const char *key, uint32_t value);

    /**
     * @brief Read string from NVS
     * @param[in] key Key name
     * @param[out] buf Buffer to store string (NULL to query size)
     * @param[in,out] len On input: buffer size. On output: actual string length
     * @return HAL_OK on success
     */
    hal_err_t (*get_str)(const char *key, char *buf, size_t *len);

    /**
     * @brief Write string to NVS
     * @param[in] key Key name
     * @param[in] value Null-terminated string
     * @return HAL_OK on success
     */
    hal_err_t (*set_str)(const char *key, const char *value);

    /**
     * @brief Read binary blob from NVS
     * @param[in] key Key name
     * @param[out] buf Buffer to store blob (NULL to query size)
     * @param[in,out] len On input: buffer size. On output: actual blob size
     * @return HAL_OK on success
     */
    hal_err_t (*get_blob)(const char *key, void *buf, size_t *len);

    /**
     * @brief Write binary blob to NVS
     * @param[in] key Key name
     * @param[in] value Pointer to data
     * @param[in] len Data length in bytes
     * @return HAL_OK on success
     */
    hal_err_t (*set_blob)(const char *key, const void *value, size_t len);

    /**
     * @brief Erase a key from NVS
     * @param[in] key Key name
     * @return HAL_OK on success, HAL_ERR_NOT_FOUND if key doesn't exist
     */
    hal_err_t (*erase_key)(const char *key);

} hal_nvs_ops_t;

/**
 * @brief Global NVS operations instance
 *
 * Platform-specific implementation selected at build time via Kconfig.
 */
extern const hal_nvs_ops_t hal_nvs;

#ifdef __cplusplus
}
#endif

#endif /* HAL_NVS_H */
