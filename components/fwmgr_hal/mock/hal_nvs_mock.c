/**
 * @file hal_nvs_mock.c
 * @brief Mock NVS HAL implementation for unit testing
 */

#include "hal_nvs.h"
#include "mock_helpers.h"
#include <string.h>
#include <stdlib.h>

/*===========================================================================*/
/* Private Definitions                                                        */
/*===========================================================================*/

#define MOCK_NVS_MAX_KEYS       32
#define MOCK_NVS_MAX_KEY_LEN    16
#define MOCK_NVS_MAX_BLOB_LEN   512

typedef enum {
    MOCK_NVS_TYPE_NONE,
    MOCK_NVS_TYPE_U8,
    MOCK_NVS_TYPE_U32,
    MOCK_NVS_TYPE_STR,
    MOCK_NVS_TYPE_BLOB,
} mock_nvs_type_t;

typedef struct {
    char key[MOCK_NVS_MAX_KEY_LEN];
    mock_nvs_type_t type;
    union {
        uint8_t u8_val;
        uint32_t u32_val;
        struct {
            uint8_t data[MOCK_NVS_MAX_BLOB_LEN];
            size_t len;
        } blob;
    } value;
} mock_nvs_entry_t;

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static mock_nvs_entry_t s_entries[MOCK_NVS_MAX_KEYS];
static size_t s_entry_count = 0;
static hal_err_t s_next_error = HAL_OK;

/*===========================================================================*/
/* Private Functions                                                          */
/*===========================================================================*/

static mock_nvs_entry_t *prv_find_entry(const char *key)
{
    for (size_t i = 0; i < s_entry_count; i++) {
        if (strcmp(s_entries[i].key, key) == 0) {
            return &s_entries[i];
        }
    }
    return NULL;
}

static mock_nvs_entry_t *prv_create_entry(const char *key)
{
    if (s_entry_count >= MOCK_NVS_MAX_KEYS) {
        return NULL;
    }
    mock_nvs_entry_t *entry = &s_entries[s_entry_count++];
    strncpy(entry->key, key, MOCK_NVS_MAX_KEY_LEN - 1);
    entry->key[MOCK_NVS_MAX_KEY_LEN - 1] = '\0';
    return entry;
}

static hal_err_t prv_check_error(void)
{
    hal_err_t err = s_next_error;
    s_next_error = HAL_OK;
    return err;
}

/*===========================================================================*/
/* Mock HAL Implementation                                                    */
/*===========================================================================*/

static hal_err_t mock_nvs_init(void)
{
    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    s_initialized = true;
    return HAL_OK;
}

static hal_err_t mock_nvs_deinit(void)
{
    s_initialized = false;
    return HAL_OK;
}

static hal_err_t mock_nvs_get_u8(const char *key, uint8_t *value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry || entry->type != MOCK_NVS_TYPE_U8) {
        return HAL_ERR_NOT_FOUND;
    }

    *value = entry->value.u8_val;
    return HAL_OK;
}

static hal_err_t mock_nvs_set_u8(const char *key, uint8_t value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry) {
        entry = prv_create_entry(key);
        if (!entry) {
            return HAL_ERR_NO_MEM;
        }
    }

    entry->type = MOCK_NVS_TYPE_U8;
    entry->value.u8_val = value;
    return HAL_OK;
}

static hal_err_t mock_nvs_get_u32(const char *key, uint32_t *value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry || entry->type != MOCK_NVS_TYPE_U32) {
        return HAL_ERR_NOT_FOUND;
    }

    *value = entry->value.u32_val;
    return HAL_OK;
}

static hal_err_t mock_nvs_set_u32(const char *key, uint32_t value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry) {
        entry = prv_create_entry(key);
        if (!entry) {
            return HAL_ERR_NO_MEM;
        }
    }

    entry->type = MOCK_NVS_TYPE_U32;
    entry->value.u32_val = value;
    return HAL_OK;
}

static hal_err_t mock_nvs_get_str(const char *key, char *buf, size_t *len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !len) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry || entry->type != MOCK_NVS_TYPE_STR) {
        return HAL_ERR_NOT_FOUND;
    }

    size_t str_len = entry->value.blob.len;
    if (buf == NULL) {
        *len = str_len + 1;
        return HAL_OK;
    }

    if (*len < str_len + 1) {
        return HAL_ERR_INVALID_SIZE;
    }

    memcpy(buf, entry->value.blob.data, str_len);
    buf[str_len] = '\0';
    *len = str_len;
    return HAL_OK;
}

static hal_err_t mock_nvs_set_str(const char *key, const char *value)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }

    size_t len = strlen(value);
    if (len >= MOCK_NVS_MAX_BLOB_LEN) {
        return HAL_ERR_INVALID_SIZE;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry) {
        entry = prv_create_entry(key);
        if (!entry) {
            return HAL_ERR_NO_MEM;
        }
    }

    entry->type = MOCK_NVS_TYPE_STR;
    memcpy(entry->value.blob.data, value, len);
    entry->value.blob.len = len;
    return HAL_OK;
}

static hal_err_t mock_nvs_get_blob(const char *key, void *buf, size_t *len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !len) {
        return HAL_ERR_INVALID_ARG;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry || entry->type != MOCK_NVS_TYPE_BLOB) {
        return HAL_ERR_NOT_FOUND;
    }

    if (buf == NULL) {
        *len = entry->value.blob.len;
        return HAL_OK;
    }

    if (*len < entry->value.blob.len) {
        return HAL_ERR_INVALID_SIZE;
    }

    memcpy(buf, entry->value.blob.data, entry->value.blob.len);
    *len = entry->value.blob.len;
    return HAL_OK;
}

static hal_err_t mock_nvs_set_blob(const char *key, const void *value, size_t len)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key || !value) {
        return HAL_ERR_INVALID_ARG;
    }
    if (len > MOCK_NVS_MAX_BLOB_LEN) {
        return HAL_ERR_INVALID_SIZE;
    }

    hal_err_t err = prv_check_error();
    if (err != HAL_OK) {
        return err;
    }

    mock_nvs_entry_t *entry = prv_find_entry(key);
    if (!entry) {
        entry = prv_create_entry(key);
        if (!entry) {
            return HAL_ERR_NO_MEM;
        }
    }

    entry->type = MOCK_NVS_TYPE_BLOB;
    memcpy(entry->value.blob.data, value, len);
    entry->value.blob.len = len;
    return HAL_OK;
}

static hal_err_t mock_nvs_erase_key(const char *key)
{
    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!key) {
        return HAL_ERR_INVALID_ARG;
    }

    for (size_t i = 0; i < s_entry_count; i++) {
        if (strcmp(s_entries[i].key, key) == 0) {
            /* Shift remaining entries */
            memmove(&s_entries[i], &s_entries[i + 1],
                    (s_entry_count - i - 1) * sizeof(mock_nvs_entry_t));
            s_entry_count--;
            return HAL_OK;
        }
    }
    return HAL_ERR_NOT_FOUND;
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_nvs_ops_t hal_nvs = {
    .init = mock_nvs_init,
    .deinit = mock_nvs_deinit,
    .get_u8 = mock_nvs_get_u8,
    .set_u8 = mock_nvs_set_u8,
    .get_u32 = mock_nvs_get_u32,
    .set_u32 = mock_nvs_set_u32,
    .get_str = mock_nvs_get_str,
    .set_str = mock_nvs_set_str,
    .get_blob = mock_nvs_get_blob,
    .set_blob = mock_nvs_set_blob,
    .erase_key = mock_nvs_erase_key,
};

/*===========================================================================*/
/* Mock Helpers                                                               */
/*===========================================================================*/

void mock_nvs_reset(void)
{
    s_initialized = false;
    s_entry_count = 0;
    s_next_error = HAL_OK;
    memset(s_entries, 0, sizeof(s_entries));
}

void mock_nvs_set_next_error(hal_err_t err)
{
    s_next_error = err;
}

void mock_nvs_preload_u8(const char *key, uint8_t value)
{
    mock_nvs_entry_t *entry = prv_create_entry(key);
    if (entry) {
        entry->type = MOCK_NVS_TYPE_U8;
        entry->value.u8_val = value;
    }
}

void mock_nvs_preload_u32(const char *key, uint32_t value)
{
    mock_nvs_entry_t *entry = prv_create_entry(key);
    if (entry) {
        entry->type = MOCK_NVS_TYPE_U32;
        entry->value.u32_val = value;
    }
}

void mock_nvs_preload_str(const char *key, const char *value)
{
    if (!value) {
        return;
    }
    size_t len = strlen(value);
    if (len >= MOCK_NVS_MAX_BLOB_LEN) {
        return;
    }

    mock_nvs_entry_t *entry = prv_create_entry(key);
    if (entry) {
        entry->type = MOCK_NVS_TYPE_STR;
        memcpy(entry->value.blob.data, value, len);
        entry->value.blob.len = len;
    }
}

void mock_nvs_preload_blob(const char *key, const void *data, size_t len)
{
    if (!data || len > MOCK_NVS_MAX_BLOB_LEN) {
        return;
    }

    mock_nvs_entry_t *entry = prv_create_entry(key);
    if (entry) {
        entry->type = MOCK_NVS_TYPE_BLOB;
        memcpy(entry->value.blob.data, data, len);
        entry->value.blob.len = len;
    }
}

bool mock_nvs_key_exists(const char *key)
{
    return prv_find_entry(key) != NULL;
}
