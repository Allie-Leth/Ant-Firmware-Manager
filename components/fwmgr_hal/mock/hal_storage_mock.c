/**
 * @file hal_storage_mock.c
 * @brief Mock Storage HAL implementation for unit testing
 */

#include "hal_storage.h"
#include "mock_helpers.h"
#include <string.h>

/*===========================================================================*/
/* Private Definitions                                                        */
/*===========================================================================*/

#define MOCK_STORAGE_MAX_SIZE   (2 * 1024 * 1024)  /* 2MB max firmware */

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static uint8_t s_firmware_data[MOCK_STORAGE_MAX_SIZE];
static size_t s_firmware_size = 0;
static bool s_file_exists = false;
static hal_err_t s_next_error = HAL_OK;

/*===========================================================================*/
/* Private Functions                                                          */
/*===========================================================================*/

static hal_err_t prv_check_error(void)
{
    hal_err_t err = s_next_error;
    s_next_error = HAL_OK;
    return err;
}

/*===========================================================================*/
/* Mock HAL Implementation                                                    */
/*===========================================================================*/

static hal_err_t mock_storage_init(void)
{
    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_initialized = true;
    return HAL_OK;
}

static hal_err_t mock_storage_deinit(void)
{
    s_initialized = false;
    return HAL_OK;
}

static hal_err_t mock_storage_read_staging(uint8_t *buf, size_t offset, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!buf) {
        return HAL_ERR_INVALID_ARG;
    }
    if (!s_file_exists) {
        return HAL_ERR_NOT_FOUND;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    if (offset >= s_firmware_size) {
        return HAL_ERR_INVALID_ARG;
    }

    size_t available = s_firmware_size - offset;
    size_t to_read = (len < available) ? len : available;

    memcpy(buf, s_firmware_data + offset, to_read);
    return HAL_OK;
}

static hal_err_t mock_storage_get_staging_size(size_t *size)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!size) {
        return HAL_ERR_INVALID_ARG;
    }
    if (!s_file_exists) {
        return HAL_ERR_NOT_FOUND;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    *size = s_firmware_size;
    return HAL_OK;
}

static hal_err_t mock_storage_erase_staging(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_file_exists = false;
    s_firmware_size = 0;
    return HAL_OK;
}

static bool mock_storage_staging_exists(void)
{
    if (!s_initialized) {
        return false;
    }
    return s_file_exists;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_storage_ops_t hal_storage = {
    .init = mock_storage_init,
    .deinit = mock_storage_deinit,
    .read_staging = mock_storage_read_staging,
    .get_staging_size = mock_storage_get_staging_size,
    .erase_staging = mock_storage_erase_staging,
    .staging_exists = mock_storage_staging_exists,
};

/*===========================================================================*/
/* Mock Helpers                                                               */
/*===========================================================================*/

void mock_storage_reset(void)
{
    s_initialized = false;
    s_firmware_size = 0;
    s_file_exists = false;
    s_next_error = HAL_OK;
    memset(s_firmware_data, 0, sizeof(s_firmware_data));
}

void mock_storage_set_firmware(const uint8_t *data, size_t len)
{
    if (!data || len > MOCK_STORAGE_MAX_SIZE) {
        return;
    }

    memcpy(s_firmware_data, data, len);
    s_firmware_size = len;
    s_file_exists = true;
}

void mock_storage_set_next_error(hal_err_t err)
{
    s_next_error = err;
}

bool mock_storage_file_exists(void)
{
    return s_file_exists;
}
