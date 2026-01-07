/**
 * @file fwmgr_state.c
 * @brief Firmware Manager state machine implementation
 */

#include "fwmgr.h"
#include "fwmgr_logic.h"
#include "hal_nvs.h"
#include "hal_storage.h"
#include "hal_ota.h"
#include "hal_watchdog.h"
#include <string.h>

/*===========================================================================*/
/* Private Definitions                                                        */
/*===========================================================================*/

/** Maximum consecutive rollbacks before giving up */
#ifndef CONFIG_FWMGR_MAX_ROLLBACK_COUNT
#define CONFIG_FWMGR_MAX_ROLLBACK_COUNT     3
#endif

/*===========================================================================*/
/* State Name Strings                                                         */
/*===========================================================================*/

static const char *s_state_names[] = {
    [FWMGR_STATE_INIT]     = "INIT",
    [FWMGR_STATE_IDLE]     = "IDLE",
    [FWMGR_STATE_VERIFY]   = "VERIFY",
    [FWMGR_STATE_BACKUP]   = "BACKUP",
    [FWMGR_STATE_WRITE]    = "WRITE",
    [FWMGR_STATE_VALIDATE] = "VALIDATE",
    [FWMGR_STATE_COMMIT]   = "COMMIT",
    [FWMGR_STATE_REBOOT]   = "REBOOT",
    [FWMGR_STATE_ROLLBACK] = "ROLLBACK",
    [FWMGR_STATE_ERROR]    = "ERROR",
};

/*===========================================================================*/
/* Private Functions                                                          */
/*===========================================================================*/

/**
 * @brief Transition to a new state
 */
static void prv_transition_to(fwmgr_context_t *ctx, fwmgr_state_t new_state)
{
    ctx->prev_state = ctx->state;
    ctx->state = new_state;
}

/**
 * @brief Transition to error state
 */
static void prv_transition_to_error(fwmgr_context_t *ctx, hal_err_t err)
{
    ctx->last_error = err;
    prv_transition_to(ctx, FWMGR_STATE_ROLLBACK);
}

/**
 * @brief Handle INIT state
 */
static hal_err_t prv_state_init(fwmgr_context_t *ctx)
{
    hal_err_t err;
    uint8_t update_rdy = 0;

    /* Check if update is pending (using pure function for testability) */
    err = hal_nvs.get_u8(HAL_NVS_KEY_UPDATE_RDY, &update_rdy);
    if (!fwmgr_should_process_update(err, update_rdy)) {
        /* No update pending or flag not found */
        if (err != HAL_OK && err != HAL_ERR_NOT_FOUND) {
            /* Actual error reading NVS */
            prv_transition_to_error(ctx, err);
            return err;
        }
        prv_transition_to(ctx, FWMGR_STATE_IDLE);
        return HAL_OK;
    }

    /* Read firmware size */
    err = hal_nvs.get_u32(HAL_NVS_KEY_FW_SIZE, &ctx->fw_size);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    /* Read firmware hash */
    size_t hash_len = sizeof(ctx->fw_hash);
    err = hal_nvs.get_blob(HAL_NVS_KEY_FW_HASH, ctx->fw_hash, &hash_len);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    /* Read rollback count */
    err = hal_nvs.get_u8(HAL_NVS_KEY_RB_COUNT, &ctx->rollback_count);
    if (err == HAL_ERR_NOT_FOUND) {
        ctx->rollback_count = 0;
    } else if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    /* Check rollback limit (using pure function for testability) */
    if (fwmgr_rollback_limit_exceeded(ctx->rollback_count,
                                       CONFIG_FWMGR_MAX_ROLLBACK_COUNT)) {
        /* Too many rollbacks - clear update flag and stay in factory */
        hal_nvs.set_u8(HAL_NVS_KEY_UPDATE_RDY, 0);
        prv_transition_to(ctx, FWMGR_STATE_ERROR);
        ctx->last_error = HAL_ERR_INVALID_STATE;
        return HAL_ERR_INVALID_STATE;
    }

    /* Update ready - proceed to verification */
    prv_transition_to(ctx, FWMGR_STATE_VERIFY);
    return HAL_OK;
}

/**
 * @brief Handle VERIFY state
 */
static hal_err_t prv_state_verify(fwmgr_context_t *ctx)
{
    hal_err_t err = fwmgr_verify_staged_firmware(ctx);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    prv_transition_to(ctx, FWMGR_STATE_BACKUP);
    return HAL_OK;
}

/**
 * @brief Handle BACKUP state
 */
static hal_err_t prv_state_backup(fwmgr_context_t *ctx)
{
    hal_err_t err = fwmgr_backup_current_app(ctx);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    prv_transition_to(ctx, FWMGR_STATE_WRITE);
    return HAL_OK;
}

/**
 * @brief Handle WRITE state
 */
static hal_err_t prv_state_write(fwmgr_context_t *ctx)
{
    hal_err_t err = fwmgr_write_firmware(ctx);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    prv_transition_to(ctx, FWMGR_STATE_VALIDATE);
    return HAL_OK;
}

/**
 * @brief Handle VALIDATE state
 */
static hal_err_t prv_state_validate(fwmgr_context_t *ctx)
{
    hal_err_t err = fwmgr_validate_written_firmware(ctx);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    prv_transition_to(ctx, FWMGR_STATE_COMMIT);
    return HAL_OK;
}

/**
 * @brief Handle COMMIT state
 */
static hal_err_t prv_state_commit(fwmgr_context_t *ctx)
{
    hal_err_t err;
    hal_ota_partition_t target;

    /* Get target partition (where we wrote the firmware) */
    err = hal_ota.get_next_update_partition(&target);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    /* Set boot partition */
    err = hal_ota.set_boot_partition(target);
    if (err != HAL_OK) {
        prv_transition_to_error(ctx, err);
        return err;
    }

    /* Clear update ready flag */
    err = hal_nvs.set_u8(HAL_NVS_KEY_UPDATE_RDY, 0);
    if (err != HAL_OK) {
        /* Non-fatal - continue to reboot */
    }

    /* Reset rollback count on successful update */
    hal_nvs.set_u8(HAL_NVS_KEY_RB_COUNT, 0);

    /* Erase staging partition */
    hal_storage.erase_staging();

    prv_transition_to(ctx, FWMGR_STATE_REBOOT);
    return HAL_OK;
}

/**
 * @brief Handle ROLLBACK state
 */
static hal_err_t prv_state_rollback(fwmgr_context_t *ctx)
{
    /* Increment rollback counter */
    ctx->rollback_count++;
    hal_nvs.set_u8(HAL_NVS_KEY_RB_COUNT, ctx->rollback_count);

    /* Don't clear update_rdy - retry on next boot if under limit */

    prv_transition_to(ctx, FWMGR_STATE_REBOOT);
    return HAL_OK;
}

/*===========================================================================*/
/* Public Functions                                                           */
/*===========================================================================*/

const char *fwmgr_state_name(fwmgr_state_t state)
{
    if (state <= FWMGR_STATE_ERROR) {
        return s_state_names[state];
    }
    return "UNKNOWN";
}

hal_err_t fwmgr_init(fwmgr_context_t *ctx)
{
    hal_err_t err;

    if (!ctx) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Clear context */
    memset(ctx, 0, sizeof(*ctx));
    ctx->state = FWMGR_STATE_INIT;

    /* Initialize HAL modules */
    err = hal_nvs.init();
    if (err != HAL_OK) {
        return err;
    }

    err = hal_storage.init();
    if (err != HAL_OK && err != HAL_ERR_NOT_FOUND) {
        /* NOT_FOUND is ok - staging might not be formatted yet */
        return err;
    }

    err = hal_ota.init();
    if (err != HAL_OK) {
        return err;
    }

    /* Run init state to determine if update is pending */
    return prv_state_init(ctx);
}

hal_err_t fwmgr_run(fwmgr_context_t *ctx)
{
    if (!ctx) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Feed watchdog at each state transition */
    hal_watchdog.feed();

    switch (ctx->state) {
        case FWMGR_STATE_INIT:
            return prv_state_init(ctx);

        case FWMGR_STATE_VERIFY:
            return prv_state_verify(ctx);

        case FWMGR_STATE_BACKUP:
            return prv_state_backup(ctx);

        case FWMGR_STATE_WRITE:
            return prv_state_write(ctx);

        case FWMGR_STATE_VALIDATE:
            return prv_state_validate(ctx);

        case FWMGR_STATE_COMMIT:
            return prv_state_commit(ctx);

        case FWMGR_STATE_ROLLBACK:
            return prv_state_rollback(ctx);

        default:
            /* Check for terminal states (using pure function for testability) */
            if (fwmgr_is_terminal_state(ctx->state)) {
                return HAL_OK;
            }
            return HAL_ERR_INVALID_STATE;
    }
}

bool fwmgr_is_update_pending(void)
{
    uint8_t update_rdy = 0;

    /* Quick init just for NVS read */
    if (hal_nvs.init() != HAL_OK) {
        return false;
    }

    hal_err_t err = hal_nvs.get_u8(HAL_NVS_KEY_UPDATE_RDY, &update_rdy);
    hal_nvs.deinit();

    return (err == HAL_OK && update_rdy == 1);
}
