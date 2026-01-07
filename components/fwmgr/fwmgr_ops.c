/**
 * @file fwmgr_ops.c
 * @brief Firmware manager I/O operations
 *
 * All streaming I/O operations: verify, backup, write, validate.
 * Pure logic is delegated to fwmgr_logic.c for testability.
 */

#include "fwmgr.h"
#include "fwmgr_logic.h"
#include "hal_storage.h"
#include "hal_ota.h"
#include "hal_watchdog.h"
#include "mbedtls/sha256.h"

/*===========================================================================*/
/* Private Definitions                                                        */
/*===========================================================================*/

/** Chunk size for streaming operations
 * NOTE: Keep this small to avoid stack overflow!
 * Main task stack is limited (~4KB default).
 */
#ifndef CONFIG_FWMGR_CHUNK_SIZE
#define CONFIG_FWMGR_CHUNK_SIZE     512
#endif

/*===========================================================================*/
/* Verify Operations                                                          */
/*===========================================================================*/

hal_err_t fwmgr_verify_staged_firmware(fwmgr_context_t *ctx)
{
    hal_err_t err;
    mbedtls_sha256_context sha_ctx;
    uint8_t chunk[CONFIG_FWMGR_CHUNK_SIZE];
    hal_sha256_hash_t calculated_hash;
    size_t offset = 0;

    if (!ctx) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Verify staging file exists */
    if (!hal_storage.staging_exists()) {
        return HAL_ERR_NOT_FOUND;
    }

    /* Verify file size matches expected */
    size_t actual_size;
    err = hal_storage.get_staging_size(&actual_size);
    if (err != HAL_OK) {
        return err;
    }

    if (!fwmgr_size_valid(ctx->fw_size, actual_size)) {
        return HAL_ERR_INVALID_SIZE;
    }

    /* Initialize SHA-256 context */
    mbedtls_sha256_init(&sha_ctx);
    if (mbedtls_sha256_starts(&sha_ctx, 0) != 0) {
        mbedtls_sha256_free(&sha_ctx);
        return HAL_FAIL;
    }

    /* Stream through firmware, calculating hash */
    ctx->bytes_processed = 0;
    while (offset < ctx->fw_size) {
        size_t to_read = ctx->fw_size - offset;
        if (to_read > CONFIG_FWMGR_CHUNK_SIZE) {
            to_read = CONFIG_FWMGR_CHUNK_SIZE;
        }

        err = hal_storage.read_staging(chunk, offset, to_read);
        if (err != HAL_OK) {
            mbedtls_sha256_free(&sha_ctx);
            return err;
        }

        if (mbedtls_sha256_update(&sha_ctx, chunk, to_read) != 0) {
            mbedtls_sha256_free(&sha_ctx);
            return HAL_FAIL;
        }

        offset += to_read;
        ctx->bytes_processed = offset;

        hal_watchdog.feed();
    }

    /* Finalize hash */
    if (mbedtls_sha256_finish(&sha_ctx, calculated_hash) != 0) {
        mbedtls_sha256_free(&sha_ctx);
        return HAL_FAIL;
    }
    mbedtls_sha256_free(&sha_ctx);

    /* Compare hashes */
    if (!fwmgr_hash_equal(calculated_hash, ctx->fw_hash)) {
        return HAL_ERR_INVALID_CRC;
    }

    return HAL_OK;
}

/*===========================================================================*/
/* Backup Operations                                                          */
/*===========================================================================*/

hal_err_t fwmgr_backup_current_app(fwmgr_context_t *ctx)
{
    hal_err_t err;
    hal_ota_partition_t running;
    hal_ota_partition_t backup_target;
    hal_ota_partition_info_t running_info;
    hal_ota_handle_t ota_handle = NULL;
    uint8_t chunk[CONFIG_FWMGR_CHUNK_SIZE];

    if (!ctx) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Get currently running partition */
    err = hal_ota.get_running_partition(&running);
    if (err != HAL_OK) {
        return err;
    }

    /* Check if backup is needed */
    if (!fwmgr_needs_backup(running)) {
        return HAL_OK;
    }

    /* Determine backup target */
    backup_target = fwmgr_get_backup_target(running);
    if (backup_target == HAL_OTA_PARTITION_UNKNOWN) {
        return HAL_ERR_INVALID_STATE;
    }

    /* Get running partition info for size */
    err = hal_ota.get_partition_info(running, &running_info);
    if (err != HAL_OK) {
        return err;
    }

    /* Begin write to backup target */
    err = hal_ota.begin(backup_target, running_info.size, &ota_handle);
    if (err != HAL_OK) {
        return err;
    }

    /* Stream copy from running to backup */
    ctx->bytes_processed = 0;
    size_t offset = 0;
    while (offset < running_info.size) {
        size_t to_copy = running_info.size - offset;
        if (to_copy > CONFIG_FWMGR_CHUNK_SIZE) {
            to_copy = CONFIG_FWMGR_CHUNK_SIZE;
        }

        err = hal_ota.read_partition(running, offset, chunk, to_copy);
        if (err != HAL_OK) {
            hal_ota.abort(ota_handle);
            return err;
        }

        err = hal_ota.write(ota_handle, chunk, to_copy);
        if (err != HAL_OK) {
            hal_ota.abort(ota_handle);
            return err;
        }

        offset += to_copy;
        ctx->bytes_processed = offset;

        hal_watchdog.feed();
    }

    err = hal_ota.end(ota_handle);
    if (err != HAL_OK) {
        return err;
    }

    return HAL_OK;
}

/*===========================================================================*/
/* Write Operations                                                           */
/*===========================================================================*/

hal_err_t fwmgr_write_firmware(fwmgr_context_t *ctx)
{
    hal_err_t err;
    hal_ota_partition_t target;
    hal_ota_handle_t ota_handle = NULL;
    uint8_t chunk[CONFIG_FWMGR_CHUNK_SIZE];

    if (!ctx) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Get target partition */
    err = hal_ota.get_next_update_partition(&target);
    if (err != HAL_OK) {
        return err;
    }

    /* Begin OTA write */
    err = hal_ota.begin(target, ctx->fw_size, &ota_handle);
    if (err != HAL_OK) {
        return err;
    }

    /* Stream firmware from staging to OTA partition */
    ctx->bytes_processed = 0;
    size_t offset = 0;
    while (offset < ctx->fw_size) {
        size_t to_write = ctx->fw_size - offset;
        if (to_write > CONFIG_FWMGR_CHUNK_SIZE) {
            to_write = CONFIG_FWMGR_CHUNK_SIZE;
        }

        err = hal_storage.read_staging(chunk, offset, to_write);
        if (err != HAL_OK) {
            hal_ota.abort(ota_handle);
            return err;
        }

        err = hal_ota.write(ota_handle, chunk, to_write);
        if (err != HAL_OK) {
            hal_ota.abort(ota_handle);
            return err;
        }

        offset += to_write;
        ctx->bytes_processed = offset;

        hal_watchdog.feed();
    }

    err = hal_ota.end(ota_handle);
    if (err != HAL_OK) {
        return err;
    }

    return HAL_OK;
}

/*===========================================================================*/
/* Validate Operations                                                        */
/*===========================================================================*/

hal_err_t fwmgr_validate_written_firmware(fwmgr_context_t *ctx)
{
    hal_err_t err;
    hal_ota_partition_t target;
    mbedtls_sha256_context sha_ctx;
    uint8_t chunk[CONFIG_FWMGR_CHUNK_SIZE];
    hal_sha256_hash_t calculated_hash;

    if (!ctx) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Get target partition (where we just wrote) */
    err = hal_ota.get_next_update_partition(&target);
    if (err != HAL_OK) {
        return err;
    }

    /* Initialize SHA-256 context */
    mbedtls_sha256_init(&sha_ctx);
    if (mbedtls_sha256_starts(&sha_ctx, 0) != 0) {
        mbedtls_sha256_free(&sha_ctx);
        return HAL_FAIL;
    }

    /* Read back written data and calculate hash */
    ctx->bytes_processed = 0;
    size_t offset = 0;
    while (offset < ctx->fw_size) {
        size_t to_read = ctx->fw_size - offset;
        if (to_read > CONFIG_FWMGR_CHUNK_SIZE) {
            to_read = CONFIG_FWMGR_CHUNK_SIZE;
        }

        err = hal_ota.read_partition(target, offset, chunk, to_read);
        if (err != HAL_OK) {
            mbedtls_sha256_free(&sha_ctx);
            return err;
        }

        if (mbedtls_sha256_update(&sha_ctx, chunk, to_read) != 0) {
            mbedtls_sha256_free(&sha_ctx);
            return HAL_FAIL;
        }

        offset += to_read;
        ctx->bytes_processed = offset;

        hal_watchdog.feed();
    }

    /* Finalize hash */
    if (mbedtls_sha256_finish(&sha_ctx, calculated_hash) != 0) {
        mbedtls_sha256_free(&sha_ctx);
        return HAL_FAIL;
    }
    mbedtls_sha256_free(&sha_ctx);

    /* Compare hashes */
    if (!fwmgr_hash_equal(calculated_hash, ctx->fw_hash)) {
        return HAL_ERR_INVALID_CRC;
    }

    return HAL_OK;
}
