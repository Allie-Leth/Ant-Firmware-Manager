/**
 * @file fwmgr_logic.h
 * @brief Pure firmware manager logic - NO I/O, fully unit testable
 *
 * All business logic with no dependencies on HAL, filesystem, or external state.
 * These functions can be tested without mocks.
 */

#ifndef FWMGR_LOGIC_H
#define FWMGR_LOGIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "fwmgr.h"
#include "hal_ota.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*===========================================================================*/
/* Constants                                                                  */
/*===========================================================================*/

#define FWMGR_SHA256_SIZE   32

/*===========================================================================*/
/* Hash and Size Validation                                                   */
/*===========================================================================*/

/**
 * @brief Compare two SHA-256 hashes for equality
 *
 * @param hash_a First hash (must be FWMGR_SHA256_SIZE bytes)
 * @param hash_b Second hash (must be FWMGR_SHA256_SIZE bytes)
 * @return true if hashes match, false otherwise (including if NULL)
 */
bool fwmgr_hash_equal(const uint8_t *hash_a, const uint8_t *hash_b);

/**
 * @brief Check if firmware size matches expected
 *
 * @param expected_size Size specified in update metadata
 * @param actual_size   Size of staged firmware file
 * @return true if sizes match
 */
bool fwmgr_size_valid(size_t expected_size, size_t actual_size);

/**
 * @brief Check if firmware size is within acceptable bounds
 *
 * @param size       Firmware size in bytes
 * @param min_size   Minimum acceptable size
 * @param max_size   Maximum acceptable size
 * @return true if min_size <= size <= max_size
 */
bool fwmgr_size_in_range(size_t size, size_t min_size, size_t max_size);

/*===========================================================================*/
/* Chunk Calculations                                                         */
/*===========================================================================*/

/**
 * @brief Calculate number of chunks needed to process firmware
 *
 * @param total_size   Total firmware size
 * @param chunk_size   Size of each chunk
 * @return Number of chunks (rounded up), 0 if chunk_size is 0
 */
size_t fwmgr_calc_chunk_count(size_t total_size, size_t chunk_size);

/**
 * @brief Calculate size of a specific chunk
 *
 * @param total_size   Total firmware size
 * @param chunk_size   Maximum chunk size
 * @param chunk_index  Which chunk (0-based)
 * @return Size of this chunk (may be less for last chunk), 0 if invalid
 */
size_t fwmgr_calc_chunk_size(size_t total_size, size_t chunk_size,
                              size_t chunk_index);

/*===========================================================================*/
/* Partition Logic                                                            */
/*===========================================================================*/

/**
 * @brief Check if backup is needed for the given partition
 *
 * @param running_partition The currently running partition
 * @return true if running from OTA slot (needs backup)
 */
bool fwmgr_needs_backup(hal_ota_partition_t running_partition);

/**
 * @brief Get the backup target partition
 *
 * @param running_partition The currently running partition
 * @return The other OTA slot, or UNKNOWN if running from factory
 */
hal_ota_partition_t fwmgr_get_backup_target(hal_ota_partition_t running_partition);

/**
 * @brief Get the partition to write new firmware to
 *
 * From factory: write to OTA_0
 * From OTA slot: write to same slot (backup already done)
 *
 * @param running_partition The currently running partition
 * @return Target partition for new firmware
 */
hal_ota_partition_t fwmgr_get_update_target(hal_ota_partition_t running_partition);

/**
 * @brief Check if a partition is a valid OTA slot
 *
 * @param partition The partition to check
 * @return true if OTA_0 or OTA_1
 */
bool fwmgr_is_ota_partition(hal_ota_partition_t partition);

/*===========================================================================*/
/* State Machine Logic                                                        */
/*===========================================================================*/

/**
 * @brief Check if state is a terminal state
 *
 * Terminal states: IDLE, REBOOT, ERROR
 *
 * @param state State to check
 * @return true if state is terminal
 */
bool fwmgr_is_terminal_state(fwmgr_state_t state);

/**
 * @brief Check if rollback limit has been exceeded
 *
 * @param rollback_count Current rollback count
 * @param max_rollbacks  Maximum allowed rollbacks
 * @return true if count >= max
 */
bool fwmgr_rollback_limit_exceeded(uint8_t rollback_count, uint8_t max_rollbacks);

/**
 * @brief Determine if update should be processed
 *
 * @param nvs_err    Error code from reading update_rdy flag
 * @param update_rdy Value of update_rdy flag (if nvs_err == HAL_OK)
 * @return true if update should be processed
 */
bool fwmgr_should_process_update(hal_err_t nvs_err, uint8_t update_rdy);

#ifdef __cplusplus
}
#endif

#endif /* FWMGR_LOGIC_H */
