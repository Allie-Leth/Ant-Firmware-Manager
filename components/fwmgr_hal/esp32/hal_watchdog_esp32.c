/**
 * @file hal_watchdog_esp32.c
 * @brief ESP32 Watchdog HAL implementation
 *
 * Wraps ESP-IDF task watchdog API.
 */

#include "hal_watchdog.h"
#include "esp_task_wdt.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "hal_watchdog";

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static bool s_task_added = false;

/*===========================================================================*/
/* HAL Implementation                                                         */
/*===========================================================================*/

static hal_err_t esp32_watchdog_init(uint32_t timeout_sec)
{
    esp_task_wdt_config_t config = {
        .timeout_ms = timeout_sec * 1000,
        .idle_core_mask = 0,  /* Don't watch idle tasks */
        .trigger_panic = true,  /* Panic on timeout for rollback */
    };

    esp_err_t err = esp_task_wdt_reconfigure(&config);
    if (err == ESP_ERR_INVALID_STATE) {
        /* WDT not initialized yet, initialize it */
        err = esp_task_wdt_init(&config);
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: watchdog init failed: %s",
                 __func__, esp_err_to_name(err));
        return HAL_FAIL;
    }

    /* Add current task to watchdog */
    err = esp_task_wdt_add(NULL);
    if (err != ESP_OK && err != ESP_ERR_INVALID_ARG) {
        /* ESP_ERR_INVALID_ARG means already added, which is fine */
        ESP_LOGE(TAG, "%s: esp_task_wdt_add failed: %s",
                 __func__, esp_err_to_name(err));
        return HAL_FAIL;
    }

    s_initialized = true;
    s_task_added = true;
    ESP_LOGI(TAG, "Watchdog initialized, timeout: %lu sec", timeout_sec);
    return HAL_OK;
}

static hal_err_t esp32_watchdog_deinit(void)
{
    if (s_task_added) {
        esp_task_wdt_delete(NULL);
        s_task_added = false;
    }

    s_initialized = false;
    return HAL_OK;
}

static hal_err_t esp32_watchdog_feed(void)
{
    if (!s_initialized || !s_task_added) {
        return HAL_ERR_NOT_INIT;
    }

    esp_err_t err = esp_task_wdt_reset();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: esp_task_wdt_reset failed: %s",
                 __func__, esp_err_to_name(err));
        return HAL_FAIL;
    }

    return HAL_OK;
}

static hal_err_t esp32_watchdog_add_current_task(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    esp_err_t err = esp_task_wdt_add(NULL);
    if (err != ESP_OK && err != ESP_ERR_INVALID_ARG) {
        ESP_LOGE(TAG, "%s: esp_task_wdt_add failed: %s",
                 __func__, esp_err_to_name(err));
        return HAL_FAIL;
    }

    s_task_added = true;
    return HAL_OK;
}

static hal_err_t esp32_watchdog_remove_current_task(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    esp_err_t err = esp_task_wdt_delete(NULL);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "%s: esp_task_wdt_delete failed: %s",
                 __func__, esp_err_to_name(err));
    }

    s_task_added = false;
    return HAL_OK;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_watchdog_ops_t hal_watchdog = {
    .init = esp32_watchdog_init,
    .deinit = esp32_watchdog_deinit,
    .feed = esp32_watchdog_feed,
    .add_current_task = esp32_watchdog_add_current_task,
    .remove_current_task = esp32_watchdog_remove_current_task,
};
