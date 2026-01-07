/**
 * @file fwmgr_logic.c
 * @brief Pure firmware manager logic - NO I/O, fully unit testable
 *
 * All business logic consolidated in one place for easy testing.
 */

#include "fwmgr_logic.h"
#include <string.h>

/*===========================================================================*/
/* Hash and Size Validation                                                   */
/*===========================================================================*/

bool fwmgr_hash_equal(const uint8_t *hash_a, const uint8_t *hash_b)
{
    if (!hash_a || !hash_b) {
        return false;
    }
    return memcmp(hash_a, hash_b, FWMGR_SHA256_SIZE) == 0;
}

bool fwmgr_size_valid(size_t expected_size, size_t actual_size)
{
    return expected_size == actual_size;
}

bool fwmgr_size_in_range(size_t size, size_t min_size, size_t max_size)
{
    return size >= min_size && size <= max_size;
}

/*===========================================================================*/
/* Chunk Calculations                                                         */
/*===========================================================================*/

size_t fwmgr_calc_chunk_count(size_t total_size, size_t chunk_size)
{
    if (chunk_size == 0) {
        return 0;
    }
    return (total_size + chunk_size - 1) / chunk_size;
}

size_t fwmgr_calc_chunk_size(size_t total_size, size_t chunk_size,
                              size_t chunk_index)
{
    if (chunk_size == 0) {
        return 0;
    }

    size_t offset = chunk_index * chunk_size;
    if (offset >= total_size) {
        return 0;
    }

    size_t remaining = total_size - offset;
    return (remaining < chunk_size) ? remaining : chunk_size;
}

/*===========================================================================*/
/* Partition Logic                                                            */
/*===========================================================================*/

bool fwmgr_needs_backup(hal_ota_partition_t running_partition)
{
    return running_partition == HAL_OTA_PARTITION_0 ||
           running_partition == HAL_OTA_PARTITION_1;
}

hal_ota_partition_t fwmgr_get_backup_target(hal_ota_partition_t running_partition)
{
    switch (running_partition) {
        case HAL_OTA_PARTITION_0:
            return HAL_OTA_PARTITION_1;
        case HAL_OTA_PARTITION_1:
            return HAL_OTA_PARTITION_0;
        default:
            return HAL_OTA_PARTITION_UNKNOWN;
    }
}

hal_ota_partition_t fwmgr_get_update_target(hal_ota_partition_t running_partition)
{
    switch (running_partition) {
        case HAL_OTA_PARTITION_FACTORY:
            return HAL_OTA_PARTITION_0;
        case HAL_OTA_PARTITION_0:
            return HAL_OTA_PARTITION_0;
        case HAL_OTA_PARTITION_1:
            return HAL_OTA_PARTITION_1;
        default:
            return HAL_OTA_PARTITION_UNKNOWN;
    }
}

bool fwmgr_is_ota_partition(hal_ota_partition_t partition)
{
    return partition == HAL_OTA_PARTITION_0 ||
           partition == HAL_OTA_PARTITION_1;
}

/*===========================================================================*/
/* State Machine Logic                                                        */
/*===========================================================================*/

bool fwmgr_is_terminal_state(fwmgr_state_t state)
{
    switch (state) {
        case FWMGR_STATE_IDLE:
        case FWMGR_STATE_REBOOT:
        case FWMGR_STATE_ERROR:
            return true;
        default:
            return false;
    }
}

bool fwmgr_rollback_limit_exceeded(uint8_t rollback_count, uint8_t max_rollbacks)
{
    return rollback_count >= max_rollbacks;
}

bool fwmgr_should_process_update(hal_err_t nvs_err, uint8_t update_rdy)
{
    if (nvs_err == HAL_ERR_NOT_FOUND) {
        return false;
    }
    if (nvs_err != HAL_OK) {
        return false;
    }
    return (update_rdy == 1);
}
