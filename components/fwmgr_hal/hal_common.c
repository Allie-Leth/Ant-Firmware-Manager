/**
 * @file hal_common.c
 * @brief Common HAL utilities
 */

#include "hal_common.h"

const char *hal_err_to_name(hal_err_t err)
{
    switch (err) {
        case HAL_OK:                return "HAL_OK";
        case HAL_FAIL:              return "HAL_FAIL";
        case HAL_ERR_NO_MEM:        return "HAL_ERR_NO_MEM";
        case HAL_ERR_INVALID_ARG:   return "HAL_ERR_INVALID_ARG";
        case HAL_ERR_INVALID_STATE: return "HAL_ERR_INVALID_STATE";
        case HAL_ERR_INVALID_SIZE:  return "HAL_ERR_INVALID_SIZE";
        case HAL_ERR_NOT_FOUND:     return "HAL_ERR_NOT_FOUND";
        case HAL_ERR_NOT_SUPPORTED: return "HAL_ERR_NOT_SUPPORTED";
        case HAL_ERR_TIMEOUT:       return "HAL_ERR_TIMEOUT";
        case HAL_ERR_INVALID_CRC:   return "HAL_ERR_INVALID_CRC";
        case HAL_ERR_NOT_INIT:      return "HAL_ERR_NOT_INIT";
        case HAL_ERR_IO:            return "HAL_ERR_IO";
        default:                    return "HAL_ERR_UNKNOWN";
    }
}
