/**
 * @file hal_ota_mock.c
 * @brief Mock OTA HAL implementation for unit testing
 */

#include "hal_ota.h"
#include "mock_helpers.h"
#include <string.h>

/*===========================================================================*/
/* Private Definitions                                                        */
/*===========================================================================*/

#define MOCK_OTA_MAX_SIZE       (2 * 1024 * 1024)  /* 2MB max firmware */
#define MOCK_OTA_PARTITION_SIZE (1536 * 1024)      /* 1.5MB default */

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static hal_ota_partition_t s_running_partition = HAL_OTA_PARTITION_0;
static hal_ota_partition_t s_boot_partition = HAL_OTA_PARTITION_0;
static bool s_boot_partition_set = false;

static hal_ota_partition_info_t s_partition_info[3] = {
    { HAL_OTA_PARTITION_0, 0x50000, MOCK_OTA_PARTITION_SIZE },
    { HAL_OTA_PARTITION_1, 0x1D0000, MOCK_OTA_PARTITION_SIZE },
    { HAL_OTA_PARTITION_FACTORY, 0x10000, 0x40000 },
};

static uint8_t s_written_data[MOCK_OTA_MAX_SIZE];
static size_t s_written_size = 0;
static hal_ota_partition_t s_write_target = HAL_OTA_PARTITION_UNKNOWN;
static bool s_write_in_progress = false;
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

static hal_err_t mock_ota_init(void)
{
    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_initialized = true;
    return HAL_OK;
}

static hal_err_t mock_ota_get_running_partition(hal_ota_partition_t *partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!partition) {
        return HAL_ERR_INVALID_ARG;
    }

    *partition = s_running_partition;
    return HAL_OK;
}

static hal_err_t mock_ota_get_boot_partition(hal_ota_partition_t *partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!partition) {
        return HAL_ERR_INVALID_ARG;
    }

    *partition = s_boot_partition;
    return HAL_OK;
}

static hal_err_t mock_ota_get_next_update_partition(hal_ota_partition_t *partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!partition) {
        return HAL_ERR_INVALID_ARG;
    }

    /* Return the partition not currently running */
    if (s_running_partition == HAL_OTA_PARTITION_0) {
        *partition = HAL_OTA_PARTITION_1;
    } else {
        *partition = HAL_OTA_PARTITION_0;
    }
    return HAL_OK;
}

static hal_err_t mock_ota_get_partition_info(hal_ota_partition_t partition,
                                              hal_ota_partition_info_t *info)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!info) {
        return HAL_ERR_INVALID_ARG;
    }

    if (partition == HAL_OTA_PARTITION_0) {
        *info = s_partition_info[0];
    } else if (partition == HAL_OTA_PARTITION_1) {
        *info = s_partition_info[1];
    } else if (partition == HAL_OTA_PARTITION_FACTORY) {
        *info = s_partition_info[2];
    } else {
        return HAL_ERR_NOT_FOUND;
    }

    return HAL_OK;
}

static hal_err_t mock_ota_read_partition(hal_ota_partition_t partition,
                                          size_t offset, uint8_t *buf, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!buf) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    /* For testing, return written data if reading from write target */
    if (partition == s_write_target && offset + len <= s_written_size) {
        memcpy(buf, s_written_data + offset, len);
        return HAL_OK;
    }

    /* Otherwise return zeros */
    memset(buf, 0, len);
    return HAL_OK;
}

static hal_err_t mock_ota_begin(hal_ota_partition_t partition, size_t image_size,
                                 hal_ota_handle_t *handle)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!handle) {
        return HAL_ERR_INVALID_ARG;
    }
    if (s_write_in_progress) {
        return HAL_ERR_INVALID_STATE;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_write_target = partition;
    s_written_size = 0;
    s_write_in_progress = true;
    *handle = (hal_ota_handle_t)1;  /* Non-null handle */

    return HAL_OK;
}

static hal_err_t mock_ota_write(hal_ota_handle_t handle, const uint8_t *data, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!handle || !data) {
        return HAL_ERR_INVALID_ARG;
    }
    if (!s_write_in_progress) {
        return HAL_ERR_INVALID_STATE;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    if (s_written_size + len > MOCK_OTA_MAX_SIZE) {
        return HAL_ERR_INVALID_SIZE;
    }

    memcpy(s_written_data + s_written_size, data, len);
    s_written_size += len;

    return HAL_OK;
}

static hal_err_t mock_ota_end(hal_ota_handle_t handle)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!handle) {
        return HAL_ERR_INVALID_ARG;
    }
    if (!s_write_in_progress) {
        return HAL_ERR_INVALID_STATE;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        s_write_in_progress = false;
        return err;
    }

    s_write_in_progress = false;
    return HAL_OK;
}

static hal_err_t mock_ota_abort(hal_ota_handle_t handle)
{
    if (!handle) {
        return HAL_ERR_INVALID_ARG;
    }

    s_write_in_progress = false;
    s_written_size = 0;
    return HAL_OK;
}

static hal_err_t mock_ota_set_boot_partition(hal_ota_partition_t partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_boot_partition = partition;
    s_boot_partition_set = true;
    return HAL_OK;
}

static hal_err_t mock_ota_mark_valid(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    return HAL_OK;
}

static hal_err_t mock_ota_mark_invalid_and_rollback(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    /* In real implementation, this would reboot */
    return HAL_OK;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_ota_ops_t hal_ota = {
    .init = mock_ota_init,
    .get_running_partition = mock_ota_get_running_partition,
    .get_boot_partition = mock_ota_get_boot_partition,
    .get_next_update_partition = mock_ota_get_next_update_partition,
    .get_partition_info = mock_ota_get_partition_info,
    .read_partition = mock_ota_read_partition,
    .begin = mock_ota_begin,
    .write = mock_ota_write,
    .end = mock_ota_end,
    .abort = mock_ota_abort,
    .set_boot_partition = mock_ota_set_boot_partition,
    .mark_valid = mock_ota_mark_valid,
    .mark_invalid_and_rollback = mock_ota_mark_invalid_and_rollback,
};

/*===========================================================================*/
/* Mock Helpers                                                               */
/*===========================================================================*/

void mock_ota_reset(void)
{
    s_initialized = false;
    s_running_partition = HAL_OTA_PARTITION_0;
    s_boot_partition = HAL_OTA_PARTITION_0;
    s_boot_partition_set = false;
    s_written_size = 0;
    s_write_target = HAL_OTA_PARTITION_UNKNOWN;
    s_write_in_progress = false;
    s_next_error = HAL_OK;
    memset(s_written_data, 0, sizeof(s_written_data));
}

void mock_ota_set_running_partition(hal_ota_partition_t partition)
{
    s_running_partition = partition;
}

void mock_ota_set_partition_info(hal_ota_partition_t partition,
                                  uint32_t address, uint32_t size)
{
    if (partition == HAL_OTA_PARTITION_0) {
        s_partition_info[0].address = address;
        s_partition_info[0].size = size;
    } else if (partition == HAL_OTA_PARTITION_1) {
        s_partition_info[1].address = address;
        s_partition_info[1].size = size;
    } else if (partition == HAL_OTA_PARTITION_FACTORY) {
        s_partition_info[2].address = address;
        s_partition_info[2].size = size;
    }
}

const uint8_t *mock_ota_get_written_data(size_t *len)
{
    if (len) {
        *len = s_written_size;
    }
    return s_written_data;
}

hal_ota_partition_t mock_ota_get_write_target(void)
{
    return s_write_target;
}

void mock_ota_set_next_error(hal_err_t err)
{
    s_next_error = err;
}

bool mock_ota_boot_partition_set(void)
{
    return s_boot_partition_set;
}

hal_ota_partition_t mock_ota_get_set_boot_partition(void)
{
    return s_boot_partition;
}
