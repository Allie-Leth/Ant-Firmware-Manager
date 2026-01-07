/**
 * @file hal_storage_esp32.c
 * @brief ESP32 Storage HAL implementation (Raw Partition Access)
 *
 * Uses direct partition access instead of LittleFS to avoid VFS crashes.
 * Staging partition format:
 *   Offset 0-3:  Magic "FWST" (FirmWare STaging)
 *   Offset 4-7:  Firmware size (4 bytes, little-endian)
 *   Offset 8+:   Firmware binary data
 */

#include "hal_storage.h"
#include "esp_partition.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "hal_storage";

/*===========================================================================*/
/* Constants                                                                  */
/*===========================================================================*/

/** Magic bytes identifying valid staging data: "FWST" */
static const uint8_t STAGING_MAGIC[4] = {'F', 'W', 'S', 'T'};

/** Offset where firmware size is stored (after magic) */
#define STAGING_SIZE_OFFSET     4

/** Offset where firmware data begins */
#define STAGING_DATA_OFFSET     8

/*===========================================================================*/
/* Private Data                                                               */
/*===========================================================================*/

static bool s_initialized = false;
static const esp_partition_t *s_staging_partition = NULL;

/*===========================================================================*/
/* Private Functions                                                          */
/*===========================================================================*/

/**
 * @brief Read staging header and validate magic
 * @param[out] fw_size Optional pointer to receive firmware size
 * @return true if valid staging header found
 */
static bool prv_read_staging_header(size_t *fw_size)
{
    ESP_LOGI(TAG, "%s: s_staging_partition=%p", __func__, (void*)s_staging_partition);

    if (!s_staging_partition) {
        ESP_LOGE(TAG, "%s: partition not found", __func__);
        return false;
    }

    ESP_LOGI(TAG, "%s: partition addr=0x%lx, size=0x%lx",
             __func__, s_staging_partition->address, s_staging_partition->size);

    uint8_t header[8];
    ESP_LOGI(TAG, "%s: calling esp_partition_read...", __func__);
    esp_err_t err = esp_partition_read(s_staging_partition, 0, header, sizeof(header));
    ESP_LOGI(TAG, "%s: esp_partition_read returned %d", __func__, err);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: partition read failed: %s", __func__, esp_err_to_name(err));
        return false;
    }

    /* Check magic */
    if (memcmp(header, STAGING_MAGIC, 4) != 0) {
        ESP_LOGD(TAG, "%s: no staging magic found (first 4 bytes: %02x %02x %02x %02x)",
                 __func__, header[0], header[1], header[2], header[3]);
        return false;
    }

    /* Read size (little-endian) */
    if (fw_size) {
        *fw_size = (size_t)header[4] |
                   ((size_t)header[5] << 8) |
                   ((size_t)header[6] << 16) |
                   ((size_t)header[7] << 24);
    }

    return true;
}

/*===========================================================================*/
/* HAL Implementation                                                         */
/*===========================================================================*/

static hal_err_t esp32_storage_init(void)
{
    ESP_LOGI(TAG, "%s: initializing raw partition access...", __func__);

    /* Find staging partition */
    s_staging_partition = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY,
        CONFIG_HAL_STAGING_PARTITION_LABEL);

    if (!s_staging_partition) {
        ESP_LOGE(TAG, "%s: staging partition '%s' not found",
                 __func__, CONFIG_HAL_STAGING_PARTITION_LABEL);
        return HAL_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "%s: found partition at 0x%lx, size 0x%lx",
             __func__, s_staging_partition->address, s_staging_partition->size);

    /* Check if valid staging data exists */
    size_t fw_size = 0;
    if (prv_read_staging_header(&fw_size)) {
        ESP_LOGI(TAG, "%s: valid staging data found, firmware size=%zu bytes",
                 __func__, fw_size);
    } else {
        ESP_LOGW(TAG, "%s: no valid staging data (partition may be empty)", __func__);
    }

    s_initialized = true;
    ESP_LOGI(TAG, "%s: storage initialized (raw partition mode)", __func__);
    return HAL_OK;
}

static hal_err_t esp32_storage_deinit(void)
{
    s_initialized = false;
    s_staging_partition = NULL;
    return HAL_OK;
}

static hal_err_t esp32_storage_read_staging(uint8_t *buf, size_t offset, size_t len)
{
    ESP_LOGD(TAG, "%s: offset=%zu, len=%zu", __func__, offset, len);

    if (!s_initialized) {
        ESP_LOGE(TAG, "%s: not initialized", __func__);
        return HAL_ERR_NOT_INIT;
    }
    if (!buf) {
        ESP_LOGE(TAG, "%s: null buffer", __func__);
        return HAL_ERR_INVALID_ARG;
    }
    if (!s_staging_partition) {
        ESP_LOGE(TAG, "%s: partition not found", __func__);
        return HAL_ERR_NOT_FOUND;
    }

    /* Calculate actual partition offset (firmware starts after header) */
    size_t partition_offset = STAGING_DATA_OFFSET + offset;

    /* Bounds check */
    if (partition_offset + len > s_staging_partition->size) {
        ESP_LOGE(TAG, "%s: read beyond partition bounds", __func__);
        return HAL_ERR_INVALID_ARG;
    }

    esp_err_t err = esp_partition_read(s_staging_partition, partition_offset, buf, len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: partition read failed: %s", __func__, esp_err_to_name(err));
        return HAL_ERR_IO;
    }

    return HAL_OK;
}

static hal_err_t esp32_storage_get_staging_size(size_t *size)
{
    ESP_LOGD(TAG, "%s: checking firmware size...", __func__);

    if (!s_initialized) {
        ESP_LOGE(TAG, "%s: not initialized", __func__);
        return HAL_ERR_NOT_INIT;
    }
    if (!size) {
        ESP_LOGE(TAG, "%s: null size pointer", __func__);
        return HAL_ERR_INVALID_ARG;
    }

    if (!prv_read_staging_header(size)) {
        ESP_LOGW(TAG, "%s: no valid staging data", __func__);
        return HAL_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "%s: firmware size=%zu bytes", __func__, *size);
    return HAL_OK;
}

static hal_err_t esp32_storage_erase_staging(void)
{
    ESP_LOGI(TAG, "%s: erasing staging partition...", __func__);

    if (!s_initialized) {
        return HAL_ERR_NOT_INIT;
    }
    if (!s_staging_partition) {
        return HAL_ERR_NOT_FOUND;
    }

    /* Erase just the header area (first sector) to invalidate staging data */
    esp_err_t err = esp_partition_erase_range(s_staging_partition, 0, 4096);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: partition erase failed: %s", __func__, esp_err_to_name(err));
        return HAL_ERR_IO;
    }

    ESP_LOGI(TAG, "%s: staging data erased", __func__);
    return HAL_OK;
}

static bool esp32_storage_staging_exists(void)
{
    ESP_LOGD(TAG, "%s: checking if staging data exists...", __func__);

    if (!s_initialized) {
        ESP_LOGW(TAG, "%s: not initialized", __func__);
        return false;
    }

    return prv_read_staging_header(NULL);
}

/*===========================================================================*/
/* Global Instance                                                            */
/*===========================================================================*/

const hal_storage_ops_t hal_storage = {
    .init = esp32_storage_init,
    .deinit = esp32_storage_deinit,
    .read_staging = esp32_storage_read_staging,
    .get_staging_size = esp32_storage_get_staging_size,
    .erase_staging = esp32_storage_erase_staging,
    .staging_exists = esp32_storage_staging_exists,
};
