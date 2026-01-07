/**
 * @file hal_ota_esp32.c
 * @brief ESP32 OTA HAL implementation
 *
 * Wraps ESP-IDF OTA API for partition management.
 */

#include "hal_ota.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_log.h"

static const char *TAG = "hal_ota";

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;

/*===========================================================================*/
/* Private Functions                                                          */
/*===========================================================================*/

/**
 * @brief Convert ESP-IDF error to HAL error
 */
static hal_err_t prv_esp_err_to_hal(esp_err_t err)
{
    switch (err) {
        case ESP_OK:                        return HAL_OK;
        case ESP_ERR_INVALID_ARG:           return HAL_ERR_INVALID_ARG;
        case ESP_ERR_NO_MEM:                return HAL_ERR_NO_MEM;
        case ESP_ERR_OTA_VALIDATE_FAILED:   return HAL_ERR_INVALID_CRC;
        case ESP_ERR_NOT_FOUND:             return HAL_ERR_NOT_FOUND;
        case ESP_ERR_INVALID_STATE:         return HAL_ERR_INVALID_STATE;
        case ESP_ERR_INVALID_SIZE:          return HAL_ERR_INVALID_SIZE;
        default:                            return HAL_FAIL;
    }
}

/**
 * @brief Convert ESP partition to HAL partition ID
 */
static hal_ota_partition_t prv_esp_partition_to_hal(const esp_partition_t *part)
{
    if (!part) {
        return HAL_OTA_PARTITION_UNKNOWN;
    }

    if (part->subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY) {
        return HAL_OTA_PARTITION_FACTORY;
    } else if (part->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0) {
        return HAL_OTA_PARTITION_0;
    } else if (part->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1) {
        return HAL_OTA_PARTITION_1;
    }

    return HAL_OTA_PARTITION_UNKNOWN;
}

/**
 * @brief Get ESP partition from HAL partition ID
 */
static const esp_partition_t *prv_hal_partition_to_esp(hal_ota_partition_t partition)
{
    esp_partition_subtype_t subtype;

    switch (partition) {
        case HAL_OTA_PARTITION_0:
            subtype = ESP_PARTITION_SUBTYPE_APP_OTA_0;
            break;
        case HAL_OTA_PARTITION_1:
            subtype = ESP_PARTITION_SUBTYPE_APP_OTA_1;
            break;
        case HAL_OTA_PARTITION_FACTORY:
            subtype = ESP_PARTITION_SUBTYPE_APP_FACTORY;
            break;
        default:
            return NULL;
    }

    return esp_partition_find_first(ESP_PARTITION_TYPE_APP, subtype, NULL);
}

/*===========================================================================*/
/* HAL Implementation                                                         */
/*===========================================================================*/

static hal_err_t esp32_ota_init(void)
{
    s_initialized = true;
    ESP_LOGI(TAG, "OTA subsystem initialized");
    return HAL_OK;
}

static hal_err_t esp32_ota_get_running_partition(hal_ota_partition_t *partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!partition) {
        return HAL_ERR_INVALID_ARG;
    }

    const esp_partition_t *running = esp_ota_get_running_partition();
    *partition = prv_esp_partition_to_hal(running);
    return HAL_OK;
}

static hal_err_t esp32_ota_get_boot_partition(hal_ota_partition_t *partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!partition) {
        return HAL_ERR_INVALID_ARG;
    }

    const esp_partition_t *boot = esp_ota_get_boot_partition();
    *partition = prv_esp_partition_to_hal(boot);
    return HAL_OK;
}

static hal_err_t esp32_ota_get_next_update_partition(hal_ota_partition_t *partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!partition) {
        return HAL_ERR_INVALID_ARG;
    }

    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    if (!next) {
        ESP_LOGE(TAG, "%s: no update partition available", __func__);
        return HAL_ERR_NOT_FOUND;
    }

    *partition = prv_esp_partition_to_hal(next);
    return HAL_OK;
}

static hal_err_t esp32_ota_get_partition_info(hal_ota_partition_t partition,
                                               hal_ota_partition_info_t *info)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!info) {
        return HAL_ERR_INVALID_ARG;
    }

    const esp_partition_t *part = prv_hal_partition_to_esp(partition);
    if (!part) {
        return HAL_ERR_NOT_FOUND;
    }

    info->id = partition;
    info->address = part->address;
    info->size = part->size;
    return HAL_OK;
}

static hal_err_t esp32_ota_read_partition(hal_ota_partition_t partition,
                                           size_t offset, uint8_t *buf, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!buf) {
        return HAL_ERR_INVALID_ARG;
    }

    const esp_partition_t *part = prv_hal_partition_to_esp(partition);
    if (!part) {
        return HAL_ERR_NOT_FOUND;
    }

    esp_err_t err = esp_partition_read(part, offset, buf, len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_partition_read failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_ota_begin(hal_ota_partition_t partition, size_t image_size,
                                  hal_ota_handle_t *handle)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!handle) {
        return HAL_ERR_INVALID_ARG;
    }

    const esp_partition_t *part = prv_hal_partition_to_esp(partition);
    if (!part) {
        return HAL_ERR_NOT_FOUND;
    }

    esp_ota_handle_t ota_handle;
    esp_err_t err = esp_ota_begin(part, image_size, &ota_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_ota_begin failed: %s",
                 __func__, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    *handle = (hal_ota_handle_t)(uintptr_t)ota_handle;
    ESP_LOGI(TAG, "OTA begin, partition: %s, size: %zu",
             part->label, image_size);
    return HAL_OK;
}

static hal_err_t esp32_ota_write(hal_ota_handle_t handle, const uint8_t *data, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!handle || !data) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_ota_handle_t ota_handle = (esp_ota_handle_t)(uintptr_t)handle;
    esp_err_t err = esp_ota_write(ota_handle, data, len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_ota_write failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_ota_end(hal_ota_handle_t handle)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!handle) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_ota_handle_t ota_handle = (esp_ota_handle_t)(uintptr_t)handle;
    esp_err_t err = esp_ota_end(ota_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_ota_end failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_ota_abort(hal_ota_handle_t handle)
{
    if (!handle) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_ota_handle_t ota_handle = (esp_ota_handle_t)(uintptr_t)handle;
    esp_err_t err = esp_ota_abort(ota_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "%s: esp_ota_abort failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_ota_set_boot_partition(hal_ota_partition_t partition)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    const esp_partition_t *part = prv_hal_partition_to_esp(partition);
    if (!part) {
        return HAL_ERR_NOT_FOUND;
    }

    esp_err_t err = esp_ota_set_boot_partition(part);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_ota_set_boot_partition failed: %s",
                 __func__, esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "Boot partition set to: %s", part->label);
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_ota_mark_valid(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_ota_mark_app_valid_cancel_rollback failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_ota_mark_invalid_and_rollback(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    ESP_LOGW(TAG, "Marking app invalid and triggering rollback");
    esp_err_t err = esp_ota_mark_app_invalid_rollback_and_reboot();
    /* This function does not return if successful */
    ESP_LOGE(TAG, "%s: esp_ota_mark_app_invalid_rollback_and_reboot failed: %s",
             __func__, esp_err_to_name(err));
    return prv_esp_err_to_hal(err);
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_ota_ops_t hal_ota = {
    .init = esp32_ota_init,
    .get_running_partition = esp32_ota_get_running_partition,
    .get_boot_partition = esp32_ota_get_boot_partition,
    .get_next_update_partition = esp32_ota_get_next_update_partition,
    .get_partition_info = esp32_ota_get_partition_info,
    .read_partition = esp32_ota_read_partition,
    .begin = esp32_ota_begin,
    .write = esp32_ota_write,
    .end = esp32_ota_end,
    .abort = esp32_ota_abort,
    .set_boot_partition = esp32_ota_set_boot_partition,
    .mark_valid = esp32_ota_mark_valid,
    .mark_invalid_and_rollback = esp32_ota_mark_invalid_and_rollback,
};
