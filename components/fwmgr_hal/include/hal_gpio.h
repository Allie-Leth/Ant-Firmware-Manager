/**
 * @file hal_gpio.h
 * @brief GPIO HAL interface for status indication
 *
 * Provides platform-independent GPIO operations for status LED.
 * Optional - provides visual feedback during update process.
 */

#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/**
 * @brief GPIO operations interface
 */
typedef struct {
    /**
     * @brief Initialize GPIO subsystem
     *
     * Configures status LED GPIO as output.
     *
     * @return HAL_OK on success
     */
    hal_err_t (*init)(void);

    /**
     * @brief Set status LED state
     * @param[in] on true = LED on, false = LED off
     * @return HAL_OK on success
     */
    hal_err_t (*set_status_led)(bool on);

    /**
     * @brief Toggle status LED
     * @return HAL_OK on success
     */
    hal_err_t (*toggle_status_led)(void);

} hal_gpio_ops_t;

/**
 * @brief Global GPIO operations instance
 *
 * Platform-specific implementation selected at build time via Kconfig.
 */
extern const hal_gpio_ops_t hal_gpio;

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
