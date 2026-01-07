/**
 * @file hal_common.h
 * @brief Common HAL definitions and error codes
 *
 * This file provides common types and error codes used across all HAL modules.
 * Application code MUST only include HAL headers, never platform-specific headers.
 */

#ifndef HAL_COMMON_H
#define HAL_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/**
 * @brief HAL error codes
 *
 * Compatible with ESP-IDF esp_err_t for easy integration.
 * Negative values indicate errors.
 */
typedef int32_t hal_err_t;

#define HAL_OK                  0       /**< Success */
#define HAL_FAIL               -1       /**< Generic failure */
#define HAL_ERR_NO_MEM         -2       /**< Out of memory */
#define HAL_ERR_INVALID_ARG    -3       /**< Invalid argument */
#define HAL_ERR_INVALID_STATE  -4       /**< Invalid state for operation */
#define HAL_ERR_INVALID_SIZE   -5       /**< Invalid size */
#define HAL_ERR_NOT_FOUND      -6       /**< Requested resource not found */
#define HAL_ERR_NOT_SUPPORTED  -7       /**< Operation not supported */
#define HAL_ERR_TIMEOUT        -8       /**< Operation timed out */
#define HAL_ERR_INVALID_CRC    -9       /**< CRC/checksum mismatch */
#define HAL_ERR_NOT_INIT       -10      /**< Module not initialized */
#define HAL_ERR_IO             -11      /**< I/O error */

/**
 * @brief Error check macro - returns on error
 */
#define HAL_CHECK(x) do {                                   \
    hal_err_t __err = (x);                                  \
    if (__err != HAL_OK) {                                  \
        return __err;                                       \
    }                                                       \
} while(0)

/**
 * @brief SHA-256 hash size in bytes
 */
#define HAL_SHA256_HASH_SIZE    32

/**
 * @brief SHA-256 hash type
 */
typedef uint8_t hal_sha256_hash_t[HAL_SHA256_HASH_SIZE];

/**
 * @brief Convert HAL error to string
 *
 * @param[in] err Error code
 * @return Error name string
 */
const char *hal_err_to_name(hal_err_t err);

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_H */
