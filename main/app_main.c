/**
 * @file app_main.c
 * @brief Firmware Manager entry point
 *
 * Minimal entry point that runs the firmware update state machine.
 * This firmware lives in the factory partition and only handles
 * applying staged firmware updates.
 */

#include "fwmgr.h"
#include "hal_watchdog.h"
#include "hal_gpio.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"

static const char *TAG = "fwmgr_main";

void app_main(void)
{
    ESP_LOGI(TAG, "ant-nexus-fwmgr starting");
    ESP_LOGI(TAG, "Firmware Manager v0.1.0");

    fwmgr_context_t ctx;
    hal_err_t err;

    /* Initialize status LED (optional) */
    err = hal_gpio.init();
    if (err != HAL_OK) {
        ESP_LOGW(TAG, "GPIO init failed: %s (continuing without LED)",
                 hal_err_to_name(err));
    }

    /* Initialize watchdog */
    err = hal_watchdog.init(CONFIG_FWMGR_WATCHDOG_TIMEOUT_SEC);
    if (err != HAL_OK) {
        ESP_LOGE(TAG, "Watchdog init failed: %s", hal_err_to_name(err));
        /* Continue anyway - better to try update than abort */
    }

    /* Initialize firmware manager */
    err = fwmgr_init(&ctx);
    if (err != HAL_OK) {
        ESP_LOGE(TAG, "fwmgr_init failed: %s", hal_err_to_name(err));
        /* Fatal - cannot continue */
        hal_gpio.set_status_led(true);  /* LED on = error */
        vTaskDelay(pdMS_TO_TICKS(5000));
        esp_restart();
    }

    ESP_LOGI(TAG, "Initial state: %s", fwmgr_state_name(ctx.state));

    /* Check if update is pending */
    if (ctx.state == FWMGR_STATE_IDLE) {
        ESP_LOGI(TAG, "No update pending, booting to app");
#ifdef CONFIG_FWMGR_DEV_MODE
        ESP_LOGW(TAG, "DEV MODE: halting instead of reboot (reflash anytime)");
        hal_gpio.set_status_led(false);
        while (1) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
#else
        /*
         * In factory build, we just restart.
         * The bootloader will boot the correct OTA partition.
         * If no OTA partition has been flashed yet, bootloader
         * will keep booting factory (us) - this is expected on
         * first boot before any app is installed.
         */
        vTaskDelay(pdMS_TO_TICKS(100));  /* Brief delay for log flush */
        esp_restart();
#endif
    }

    ESP_LOGI(TAG, "Update pending, firmware size: %lu bytes", ctx.fw_size);

    /* Run state machine until complete */
    while (ctx.state != FWMGR_STATE_REBOOT &&
           ctx.state != FWMGR_STATE_ERROR &&
           ctx.state != FWMGR_STATE_IDLE) {

        /* Feed watchdog */
        hal_watchdog.feed();

        /* Toggle LED for visual feedback */
        hal_gpio.toggle_status_led();

        /* Run one state machine iteration */
        err = fwmgr_run(&ctx);
        if (err != HAL_OK) {
            ESP_LOGE(TAG, "fwmgr_run error: %s in state %s",
                     hal_err_to_name(err), fwmgr_state_name(ctx.state));
        }

        ESP_LOGI(TAG, "State: %s, processed: %lu bytes",
                 fwmgr_state_name(ctx.state), ctx.bytes_processed);

        /* Small delay between states for log readability */
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    /* Handle final state */
    if (ctx.state == FWMGR_STATE_ERROR) {
        ESP_LOGE(TAG, "Update FAILED, error: %s (previous state: %s)",
                 hal_err_to_name(ctx.last_error),
                 fwmgr_state_name(ctx.prev_state));

        /* LED solid on = error */
        hal_gpio.set_status_led(true);

        /* Wait before restart to allow log reading */
        vTaskDelay(pdMS_TO_TICKS(5000));
    } else if (ctx.state == FWMGR_STATE_REBOOT) {
        if (ctx.prev_state == FWMGR_STATE_ROLLBACK) {
            ESP_LOGW(TAG, "Update failed, rollback triggered (count: %d)",
                     ctx.rollback_count);
        } else {
            ESP_LOGI(TAG, "Update SUCCESS, rebooting to new firmware");
        }

        /* LED off before reboot */
        hal_gpio.set_status_led(false);

        /* Brief delay for log flush */
        vTaskDelay(pdMS_TO_TICKS(100));
    }

#ifdef CONFIG_FWMGR_DEV_MODE
    ESP_LOGW(TAG, "DEV MODE: halting instead of reboot (reflash anytime)");
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#else
    ESP_LOGI(TAG, "Restarting...");
    esp_restart();
#endif
}
