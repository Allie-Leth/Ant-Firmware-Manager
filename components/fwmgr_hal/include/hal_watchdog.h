/**
 * @file hal_watchdog.h
 * @brief Task watchdog HAL interface
 *
 * Provides platform-independent watchdog timer operations for
 * supervising update operations. If update hangs, watchdog triggers
 * automatic rollback.
 */

#ifndef HAL_WATCHDOG_H
#define HAL_WATCHDOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/**
 * @brief Default watchdog timeout in seconds
 */
#define HAL_WATCHDOG_DEFAULT_TIMEOUT_SEC    30

/**
 * @brief Watchdog operations interface
 */
typedef struct {
    /**
     * @brief Initialize and start watchdog timer
     *
     * Configures the task watchdog with specified timeout.
     * Current task is automatically added to supervision.
     *
     * @param[in] timeout_sec Timeout in seconds
     * @return HAL_OK on success
     */
    hal_err_t (*init)(uint32_t timeout_sec);

    /**
     * @brief Deinitialize and stop watchdog timer
     * @return HAL_OK on success
     */
    hal_err_t (*deinit)(void);

    /**
     * @brief Feed (reset) the watchdog timer
     *
     * Must be called periodically during long operations
     * to prevent watchdog timeout.
     *
     * @return HAL_OK on success
     */
    hal_err_t (*feed)(void);

    /**
     * @brief Add current task to watchdog supervision
     * @return HAL_OK on success
     */
    hal_err_t (*add_current_task)(void);

    /**
     * @brief Remove current task from watchdog supervision
     * @return HAL_OK on success
     */
    hal_err_t (*remove_current_task)(void);

} hal_watchdog_ops_t;

/**
 * @brief Global watchdog operations instance
 *
 * Platform-specific implementation selected at build time via Kconfig.
 */
extern const hal_watchdog_ops_t hal_watchdog;

#ifdef __cplusplus
}
#endif

#endif /* HAL_WATCHDOG_H */
