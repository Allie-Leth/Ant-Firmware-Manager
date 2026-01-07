/**
 * @file hal_gpio_esp32.c
 * @brief ESP32 GPIO HAL implementation
 *
 * Provides status LED control for visual feedback during updates.
 */

#include "hal_gpio.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "hal_gpio";

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static bool s_led_state = false;

/*===========================================================================*/
/* HAL Implementation                                                         */
/*===========================================================================*/

static hal_err_t esp32_gpio_init(void)
{
#if CONFIG_HAL_STATUS_LED_GPIO >= 0
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_HAL_STATUS_LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&io_conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: gpio_config failed: %s",
                 __func__, esp_err_to_name(err));
        return HAL_FAIL;
    }

    /* Start with LED off */
    gpio_set_level(CONFIG_HAL_STATUS_LED_GPIO, 0);
    s_led_state = false;

    ESP_LOGI(TAG, "GPIO initialized, status LED: GPIO%d",
             CONFIG_HAL_STATUS_LED_GPIO);
#else
    ESP_LOGI(TAG, "Status LED disabled");
#endif

    s_initialized = true;
    return HAL_OK;
}

static hal_err_t esp32_gpio_set_status_led(bool on)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

#if CONFIG_HAL_STATUS_LED_GPIO >= 0
    gpio_set_level(CONFIG_HAL_STATUS_LED_GPIO, on ? 1 : 0);
    s_led_state = on;
#else
    (void)on;
#endif

    return HAL_OK;
}

static hal_err_t esp32_gpio_toggle_status_led(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

#if CONFIG_HAL_STATUS_LED_GPIO >= 0
    s_led_state = !s_led_state;
    gpio_set_level(CONFIG_HAL_STATUS_LED_GPIO, s_led_state ? 1 : 0);
#endif

    return HAL_OK;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_gpio_ops_t hal_gpio = {
    .init = esp32_gpio_init,
    .set_status_led = esp32_gpio_set_status_led,
    .toggle_status_led = esp32_gpio_toggle_status_led,
};
