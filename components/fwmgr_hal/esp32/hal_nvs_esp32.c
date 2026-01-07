/**
 * @file hal_nvs_esp32.c
 * @brief ESP32 NVS HAL implementation
 *
 * Wraps ESP-IDF NVS API for the firmware manager.
 */

#include "hal_nvs.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

static const char *TAG = "hal_nvs";

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static nvs_handle_t s_nvs_handle;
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
        case ESP_OK:                    return HAL_OK;
        case ESP_ERR_NVS_NOT_FOUND:     return HAL_ERR_NOT_FOUND;
        case ESP_ERR_NVS_INVALID_HANDLE: return HAL_ERR_NOT_INIT;
        case ESP_ERR_INVALID_ARG:       return HAL_ERR_INVALID_ARG;
        case ESP_ERR_NO_MEM:            return HAL_ERR_NO_MEM;
        case ESP_ERR_NVS_INVALID_LENGTH: return HAL_ERR_INVALID_SIZE;
        default:                        return HAL_FAIL;
    }
}

/*===========================================================================*/
/* HAL Implementation                                                         */
/*===========================================================================*/

static hal_err_t esp32_nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "%s: NVS partition needs erase", __func__);
        err = nvs_flash_erase();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "%s: nvs_flash_erase failed: %s",
                     __func__, esp_err_to_name(err));
            return prv_esp_err_to_hal(err);
        }
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_flash_init failed: %s",
                 __func__, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    err = nvs_open(HAL_NVS_NAMESPACE, NVS_READWRITE, &s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_open failed: %s",
                 __func__, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    s_initialized = true;
    ESP_LOGI(TAG, "NVS initialized, namespace: %s", HAL_NVS_NAMESPACE);
    return HAL_OK;
}

static hal_err_t esp32_nvs_deinit(void)
{
    if (s_initialized) {
        nvs_close(s_nvs_handle);
        s_initialized = false;
    }
    return HAL_OK;
}

static hal_err_t esp32_nvs_get_u8(const char *key, uint8_t *value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_get_u8(s_nvs_handle, key, value);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "%s: nvs_get_u8(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_set_u8(const char *key, uint8_t value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_set_u8(s_nvs_handle, key, value);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_set_u8(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    err = nvs_commit(s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_commit failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_get_u32(const char *key, uint32_t *value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_get_u32(s_nvs_handle, key, value);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "%s: nvs_get_u32(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_set_u32(const char *key, uint32_t value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_set_u32(s_nvs_handle, key, value);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_set_u32(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    err = nvs_commit(s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_commit failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_get_str(const char *key, char *buf, size_t *len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !len) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_get_str(s_nvs_handle, key, buf, len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "%s: nvs_get_str(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_set_str(const char *key, const char *value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_set_str(s_nvs_handle, key, value);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_set_str(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    err = nvs_commit(s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_commit failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_get_blob(const char *key, void *buf, size_t *len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !len) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_get_blob(s_nvs_handle, key, buf, len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "%s: nvs_get_blob(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_set_blob(const char *key, const void *value, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_set_blob(s_nvs_handle, key, value, len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_set_blob(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    err = nvs_commit(s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: nvs_commit failed: %s",
                 __func__, esp_err_to_name(err));
    }
    return prv_esp_err_to_hal(err);
}

static hal_err_t esp32_nvs_erase_key(const char *key)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key) {
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = nvs_erase_key(s_nvs_handle, key);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "%s: nvs_erase_key(%s) failed: %s",
                 __func__, key, esp_err_to_name(err));
        return prv_esp_err_to_hal(err);
    }

    if (err == ESP_OK) {
        err = nvs_commit(s_nvs_handle);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "%s: nvs_commit failed: %s",
                     __func__, esp_err_to_name(err));
        }
    }
    return prv_esp_err_to_hal(err);
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_nvs_ops_t hal_nvs = {
    .init = esp32_nvs_init,
    .deinit = esp32_nvs_deinit,
    .get_u8 = esp32_nvs_get_u8,
    .set_u8 = esp32_nvs_set_u8,
    .get_u32 = esp32_nvs_get_u32,
    .set_u32 = esp32_nvs_set_u32,
    .get_str = esp32_nvs_get_str,
    .set_str = esp32_nvs_set_str,
    .get_blob = esp32_nvs_get_blob,
    .set_blob = esp32_nvs_set_blob,
    .erase_key = esp32_nvs_erase_key,
};
