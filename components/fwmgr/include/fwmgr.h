/**
 * @file fwmgr.h
 * @brief Firmware Manager public API
 *
 * Provides the main interface for the firmware update state machine.
 * This is the core logic that reads staged firmware, verifies it,
 * backs up the current app, writes the new firmware, and commits.
 */

#ifndef FWMGR_H
#define FWMGR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/**
 * @brief Firmware manager states
 *
 * State machine flow:
 *   INIT -> IDLE (no update pending) -> return to app
 *   INIT -> VERIFY -> BACKUP -> WRITE -> VALIDATE -> COMMIT -> REBOOT
 *
 * Error from any state -> ROLLBACK -> REBOOT
 */
typedef enum {
    FWMGR_STATE_INIT = 0,       /**< Initial state - read NVS flags */
    FWMGR_STATE_IDLE,           /**< No update pending - normal boot */
    FWMGR_STATE_VERIFY,         /**< Verifying staged firmware hash */
    FWMGR_STATE_BACKUP,         /**< Backing up current app to inactive slot */
    FWMGR_STATE_WRITE,          /**< Writing new firmware to OTA partition */
    FWMGR_STATE_VALIDATE,       /**< Validating written firmware hash */
    FWMGR_STATE_COMMIT,         /**< Setting boot partition, clearing flags */
    FWMGR_STATE_REBOOT,         /**< Ready to reboot to new firmware */
    FWMGR_STATE_ROLLBACK,       /**< Error recovery - rollback to backup */
    FWMGR_STATE_ERROR,          /**< Unrecoverable error */
} fwmgr_state_t;

/**
 * @brief Firmware manager context
 *
 * Holds state machine state and operation data.
 * Initialize with fwmgr_init() before use.
 */
typedef struct {
    fwmgr_state_t state;        /**< Current state */
    fwmgr_state_t prev_state;   /**< Previous state (for debugging) */
    hal_err_t last_error;       /**< Last error code */
    uint32_t fw_size;           /**< Expected firmware size from NVS */
    hal_sha256_hash_t fw_hash;  /**< Expected firmware hash from NVS */
    uint32_t bytes_processed;   /**< Bytes processed in current operation */
    uint8_t rollback_count;     /**< Consecutive rollback counter */
} fwmgr_context_t;

/**
 * @brief Initialize firmware manager
 *
 * Initializes all HAL modules and reads NVS state to determine
 * if an update is pending.
 *
 * After init:
 * - state == FWMGR_STATE_IDLE if no update pending
 * - state == FWMGR_STATE_VERIFY if update is ready
 *
 * @param[out] ctx Context to initialize
 * @return HAL_OK on success
 */
hal_err_t fwmgr_init(fwmgr_context_t *ctx);

/**
 * @brief Run one iteration of the state machine
 *
 * Call this in a loop until state is IDLE, REBOOT, or ERROR.
 * Each call advances the state machine one step and feeds
 * the watchdog.
 *
 * @param[in,out] ctx Firmware manager context
 * @return HAL_OK on success, error code on failure
 */
hal_err_t fwmgr_run(fwmgr_context_t *ctx);

/**
 * @brief Get current state name as string
 *
 * @param[in] state State value
 * @return State name string (never NULL)
 */
const char *fwmgr_state_name(fwmgr_state_t state);

/**
 * @brief Check if update is pending
 *
 * Quick check of NVS update_rdy flag without full initialization.
 * Useful for app firmware to check if it should reboot to factory.
 *
 * @return true if update is pending
 */
bool fwmgr_is_update_pending(void);

/*===========================================================================*/
/* Internal functions (exposed for unit testing)                             */
/*===========================================================================*/

/**
 * @brief Verify staged firmware hash
 *
 * Reads firmware from staging partition, calculates SHA-256,
 * and compares to expected hash in context.
 *
 * @param[in,out] ctx Firmware manager context
 * @return HAL_OK if hash matches, HAL_ERR_INVALID_CRC if mismatch
 */
hal_err_t fwmgr_verify_staged_firmware(fwmgr_context_t *ctx);

/**
 * @brief Backup current app partition
 *
 * Copies running partition to the other OTA slot.
 *
 * @param[in,out] ctx Firmware manager context
 * @return HAL_OK on success
 */
hal_err_t fwmgr_backup_current_app(fwmgr_context_t *ctx);

/**
 * @brief Write staged firmware to OTA partition
 *
 * Streams firmware from staging to target OTA partition.
 *
 * @param[in,out] ctx Firmware manager context
 * @return HAL_OK on success
 */
hal_err_t fwmgr_write_firmware(fwmgr_context_t *ctx);

/**
 * @brief Validate written firmware
 *
 * Reads back written firmware and verifies hash.
 *
 * @param[in,out] ctx Firmware manager context
 * @return HAL_OK if hash matches
 */
hal_err_t fwmgr_validate_written_firmware(fwmgr_context_t *ctx);

#ifdef __cplusplus
}
#endif

#endif /* FWMGR_H */
