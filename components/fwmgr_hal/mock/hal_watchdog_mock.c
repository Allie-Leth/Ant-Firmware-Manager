/**
 * @file hal_watchdog_mock.c
 * @brief Mock Watchdog HAL implementation for unit testing
 */

#include "hal_watchdog.h"
#include "mock_helpers.h"

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static uint32_t s_timeout_sec = 0;
static uint32_t s_feed_count = 0;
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

static hal_err_t mock_watchdog_init(uint32_t timeout_sec)
{
    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_initialized = true;
    s_timeout_sec = timeout_sec;
    s_feed_count = 0;
    return HAL_OK;
}

static hal_err_t mock_watchdog_deinit(void)
{
    s_initialized = false;
    s_timeout_sec = 0;
    return HAL_OK;
}

static hal_err_t mock_watchdog_feed(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_feed_count++;
    return HAL_OK;
}

static hal_err_t mock_watchdog_add_current_task(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    return HAL_OK;
}

static hal_err_t mock_watchdog_remove_current_task(void)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }

    return HAL_OK;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_watchdog_ops_t hal_watchdog = {
    .init = mock_watchdog_init,
    .deinit = mock_watchdog_deinit,
    .feed = mock_watchdog_feed,
    .add_current_task = mock_watchdog_add_current_task,
    .remove_current_task = mock_watchdog_remove_current_task,
};

/*===========================================================================*/
/* Mock Helpers                                                               */
/*===========================================================================*/

void mock_watchdog_reset(void)
{
    s_initialized = false;
    s_timeout_sec = 0;
    s_feed_count = 0;
    s_next_error = HAL_OK;
}

uint32_t mock_watchdog_get_feed_count(void)
{
    return s_feed_count;
}

bool mock_watchdog_is_initialized(void)
{
    return s_initialized;
}

uint32_t mock_watchdog_get_timeout(void)
{
    return s_timeout_sec;
}
