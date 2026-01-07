/**
 * @file hal_gpio_mock.c
 * @brief Mock GPIO HAL implementation for unit testing
 */

#include "hal_gpio.h"
#include "mock_helpers.h"

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static bool s_led_state = false;
static uint32_t s_toggle_count = 0;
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

static hal_err_t mock_gpio_init(void)
{
    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_initialized = true;
    s_led_state = false;
    s_toggle_count = 0;
    return HAL_OK;
}

static hal_err_t mock_gpio_set_status_led(bool on)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_led_state = on;
    return HAL_OK;
}

static hal_err_t mock_gpio_toggle_status_led(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_led_state = !s_led_state;
    s_toggle_count++;
    return HAL_OK;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_gpio_ops_t hal_gpio = {
    .init = mock_gpio_init,
    .set_status_led = mock_gpio_set_status_led,
    .toggle_status_led = mock_gpio_toggle_status_led,
};

/*===========================================================================*/
/* Mock Helpers                                                               */
/*===========================================================================*/

void mock_gpio_reset(void)
{
    s_initialized = false;
    s_led_state = false;
    s_toggle_count = 0;
    s_next_error = HAL_OK;
}

bool mock_gpio_get_status_led(void)
{
    return s_led_state;
}

uint32_t mock_gpio_get_toggle_count(void)
{
    return s_toggle_count;
}
