/**
 * @file test_fwmgr_logic.c
 * @brief Unit tests for all pure firmware manager logic
 *
 * These tests require NO mocks - they test pure functions directly.
 * All 70 tests in one place for easy maintenance.
 */

#include "unity.h"
#include "fwmgr_logic.h"
#include <string.h>

/*===========================================================================*/
/* Hash Comparison Tests                                                      */
/*===========================================================================*/

void test_hash_equal_identical_hashes(void)
{
    uint8_t hash_a[FWMGR_SHA256_SIZE] = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
        0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
        0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20
    };
    uint8_t hash_b[FWMGR_SHA256_SIZE];
    memcpy(hash_b, hash_a, FWMGR_SHA256_SIZE);

    TEST_ASSERT_TRUE(fwmgr_hash_equal(hash_a, hash_b));
}

void test_hash_equal_different_hashes(void)
{
    uint8_t hash_a[FWMGR_SHA256_SIZE] = {0};
    uint8_t hash_b[FWMGR_SHA256_SIZE] = {0};
    hash_b[0] = 0xFF;

    TEST_ASSERT_FALSE(fwmgr_hash_equal(hash_a, hash_b));
}

void test_hash_equal_last_byte_different(void)
{
    uint8_t hash_a[FWMGR_SHA256_SIZE] = {0};
    uint8_t hash_b[FWMGR_SHA256_SIZE] = {0};
    hash_b[FWMGR_SHA256_SIZE - 1] = 0x01;

    TEST_ASSERT_FALSE(fwmgr_hash_equal(hash_a, hash_b));
}

void test_hash_equal_null_first(void)
{
    uint8_t hash[FWMGR_SHA256_SIZE] = {0};
    TEST_ASSERT_FALSE(fwmgr_hash_equal(NULL, hash));
}

void test_hash_equal_null_second(void)
{
    uint8_t hash[FWMGR_SHA256_SIZE] = {0};
    TEST_ASSERT_FALSE(fwmgr_hash_equal(hash, NULL));
}

void test_hash_equal_both_null(void)
{
    TEST_ASSERT_FALSE(fwmgr_hash_equal(NULL, NULL));
}

void test_hash_equal_all_zeros(void)
{
    uint8_t hash_a[FWMGR_SHA256_SIZE] = {0};
    uint8_t hash_b[FWMGR_SHA256_SIZE] = {0};
    TEST_ASSERT_TRUE(fwmgr_hash_equal(hash_a, hash_b));
}

void test_hash_equal_all_ones(void)
{
    uint8_t hash_a[FWMGR_SHA256_SIZE];
    uint8_t hash_b[FWMGR_SHA256_SIZE];
    memset(hash_a, 0xFF, FWMGR_SHA256_SIZE);
    memset(hash_b, 0xFF, FWMGR_SHA256_SIZE);
    TEST_ASSERT_TRUE(fwmgr_hash_equal(hash_a, hash_b));
}

/*===========================================================================*/
/* Size Validation Tests                                                      */
/*===========================================================================*/

void test_size_valid_equal(void)
{
    TEST_ASSERT_TRUE(fwmgr_size_valid(1024, 1024));
}

void test_size_valid_expected_larger(void)
{
    TEST_ASSERT_FALSE(fwmgr_size_valid(2048, 1024));
}

void test_size_valid_actual_larger(void)
{
    TEST_ASSERT_FALSE(fwmgr_size_valid(1024, 2048));
}

void test_size_valid_zero(void)
{
    TEST_ASSERT_TRUE(fwmgr_size_valid(0, 0));
}

void test_size_valid_large_values(void)
{
    size_t large = 16 * 1024 * 1024;
    TEST_ASSERT_TRUE(fwmgr_size_valid(large, large));
}

void test_size_in_range_within(void)
{
    TEST_ASSERT_TRUE(fwmgr_size_in_range(500, 100, 1000));
}

void test_size_in_range_at_min(void)
{
    TEST_ASSERT_TRUE(fwmgr_size_in_range(100, 100, 1000));
}

void test_size_in_range_at_max(void)
{
    TEST_ASSERT_TRUE(fwmgr_size_in_range(1000, 100, 1000));
}

void test_size_in_range_below_min(void)
{
    TEST_ASSERT_FALSE(fwmgr_size_in_range(50, 100, 1000));
}

void test_size_in_range_above_max(void)
{
    TEST_ASSERT_FALSE(fwmgr_size_in_range(1500, 100, 1000));
}

void test_size_in_range_zero_allowed(void)
{
    TEST_ASSERT_TRUE(fwmgr_size_in_range(0, 0, 1000));
}

/*===========================================================================*/
/* Chunk Calculation Tests                                                    */
/*===========================================================================*/

void test_chunk_count_exact_division(void)
{
    TEST_ASSERT_EQUAL(4, fwmgr_calc_chunk_count(4096, 1024));
}

void test_chunk_count_with_remainder(void)
{
    TEST_ASSERT_EQUAL(5, fwmgr_calc_chunk_count(4097, 1024));
}

void test_chunk_count_single_chunk(void)
{
    TEST_ASSERT_EQUAL(1, fwmgr_calc_chunk_count(100, 1024));
}

void test_chunk_count_zero_total(void)
{
    TEST_ASSERT_EQUAL(0, fwmgr_calc_chunk_count(0, 1024));
}

void test_chunk_count_zero_chunk_size(void)
{
    TEST_ASSERT_EQUAL(0, fwmgr_calc_chunk_count(1024, 0));
}

void test_chunk_count_large_firmware(void)
{
    TEST_ASSERT_EQUAL(256, fwmgr_calc_chunk_count(1024 * 1024, 4096));
}

void test_chunk_size_first_chunk(void)
{
    TEST_ASSERT_EQUAL(1024, fwmgr_calc_chunk_size(4096, 1024, 0));
}

void test_chunk_size_middle_chunk(void)
{
    TEST_ASSERT_EQUAL(1024, fwmgr_calc_chunk_size(4096, 1024, 2));
}

void test_chunk_size_last_chunk_full(void)
{
    TEST_ASSERT_EQUAL(1024, fwmgr_calc_chunk_size(4096, 1024, 3));
}

void test_chunk_size_last_chunk_partial(void)
{
    TEST_ASSERT_EQUAL(1, fwmgr_calc_chunk_size(4097, 1024, 4));
}

void test_chunk_size_beyond_end(void)
{
    TEST_ASSERT_EQUAL(0, fwmgr_calc_chunk_size(4096, 1024, 10));
}

void test_chunk_size_zero_chunk_size(void)
{
    TEST_ASSERT_EQUAL(0, fwmgr_calc_chunk_size(4096, 0, 0));
}

void test_chunk_size_single_byte_firmware(void)
{
    TEST_ASSERT_EQUAL(1, fwmgr_calc_chunk_size(1, 4096, 0));
}

/*===========================================================================*/
/* Partition Logic Tests                                                      */
/*===========================================================================*/

void test_needs_backup_from_ota0(void)
{
    TEST_ASSERT_TRUE(fwmgr_needs_backup(HAL_OTA_PARTITION_0));
}

void test_needs_backup_from_ota1(void)
{
    TEST_ASSERT_TRUE(fwmgr_needs_backup(HAL_OTA_PARTITION_1));
}

void test_needs_backup_from_factory(void)
{
    TEST_ASSERT_FALSE(fwmgr_needs_backup(HAL_OTA_PARTITION_FACTORY));
}

void test_needs_backup_unknown(void)
{
    TEST_ASSERT_FALSE(fwmgr_needs_backup(HAL_OTA_PARTITION_UNKNOWN));
}

void test_backup_target_from_ota0(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_1,
                      fwmgr_get_backup_target(HAL_OTA_PARTITION_0));
}

void test_backup_target_from_ota1(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_0,
                      fwmgr_get_backup_target(HAL_OTA_PARTITION_1));
}

void test_backup_target_from_factory(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_UNKNOWN,
                      fwmgr_get_backup_target(HAL_OTA_PARTITION_FACTORY));
}

void test_backup_target_unknown(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_UNKNOWN,
                      fwmgr_get_backup_target(HAL_OTA_PARTITION_UNKNOWN));
}

void test_update_target_from_factory(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_0,
                      fwmgr_get_update_target(HAL_OTA_PARTITION_FACTORY));
}

void test_update_target_from_ota0(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_0,
                      fwmgr_get_update_target(HAL_OTA_PARTITION_0));
}

void test_update_target_from_ota1(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_1,
                      fwmgr_get_update_target(HAL_OTA_PARTITION_1));
}

void test_update_target_unknown(void)
{
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_UNKNOWN,
                      fwmgr_get_update_target(HAL_OTA_PARTITION_UNKNOWN));
}

void test_is_ota_partition_ota0(void)
{
    TEST_ASSERT_TRUE(fwmgr_is_ota_partition(HAL_OTA_PARTITION_0));
}

void test_is_ota_partition_ota1(void)
{
    TEST_ASSERT_TRUE(fwmgr_is_ota_partition(HAL_OTA_PARTITION_1));
}

void test_is_ota_partition_factory(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_ota_partition(HAL_OTA_PARTITION_FACTORY));
}

void test_is_ota_partition_unknown(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_ota_partition(HAL_OTA_PARTITION_UNKNOWN));
}

void test_backup_and_update_are_different_when_from_ota(void)
{
    hal_ota_partition_t backup = fwmgr_get_backup_target(HAL_OTA_PARTITION_0);
    hal_ota_partition_t update = fwmgr_get_update_target(HAL_OTA_PARTITION_0);

    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_1, backup);
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_0, update);
    TEST_ASSERT_NOT_EQUAL(backup, update);
}

void test_double_backup_returns_original(void)
{
    hal_ota_partition_t first = fwmgr_get_backup_target(HAL_OTA_PARTITION_0);
    hal_ota_partition_t second = fwmgr_get_backup_target(first);
    TEST_ASSERT_EQUAL(HAL_OTA_PARTITION_0, second);
}

/*===========================================================================*/
/* State Machine Logic Tests                                                  */
/*===========================================================================*/

void test_is_terminal_state_idle(void)
{
    TEST_ASSERT_TRUE(fwmgr_is_terminal_state(FWMGR_STATE_IDLE));
}

void test_is_terminal_state_reboot(void)
{
    TEST_ASSERT_TRUE(fwmgr_is_terminal_state(FWMGR_STATE_REBOOT));
}

void test_is_terminal_state_error(void)
{
    TEST_ASSERT_TRUE(fwmgr_is_terminal_state(FWMGR_STATE_ERROR));
}

void test_is_terminal_state_init(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_INIT));
}

void test_is_terminal_state_verify(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_VERIFY));
}

void test_is_terminal_state_backup(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_BACKUP));
}

void test_is_terminal_state_write(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_WRITE));
}

void test_is_terminal_state_validate(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_VALIDATE));
}

void test_is_terminal_state_commit(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_COMMIT));
}

void test_is_terminal_state_rollback(void)
{
    TEST_ASSERT_FALSE(fwmgr_is_terminal_state(FWMGR_STATE_ROLLBACK));
}

void test_rollback_limit_zero_count(void)
{
    TEST_ASSERT_FALSE(fwmgr_rollback_limit_exceeded(0, 3));
}

void test_rollback_limit_below_max(void)
{
    TEST_ASSERT_FALSE(fwmgr_rollback_limit_exceeded(2, 3));
}

void test_rollback_limit_at_max(void)
{
    TEST_ASSERT_TRUE(fwmgr_rollback_limit_exceeded(3, 3));
}

void test_rollback_limit_above_max(void)
{
    TEST_ASSERT_TRUE(fwmgr_rollback_limit_exceeded(5, 3));
}

void test_rollback_limit_max_one(void)
{
    TEST_ASSERT_FALSE(fwmgr_rollback_limit_exceeded(0, 1));
    TEST_ASSERT_TRUE(fwmgr_rollback_limit_exceeded(1, 1));
}

void test_rollback_limit_max_zero(void)
{
    TEST_ASSERT_TRUE(fwmgr_rollback_limit_exceeded(0, 0));
}

void test_should_process_update_flag_set(void)
{
    TEST_ASSERT_TRUE(fwmgr_should_process_update(HAL_OK, 1));
}

void test_should_process_update_flag_not_set(void)
{
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_OK, 0));
}

void test_should_process_update_flag_other_value(void)
{
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_OK, 2));
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_OK, 255));
}

void test_should_process_update_not_found(void)
{
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_ERR_NOT_FOUND, 0));
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_ERR_NOT_FOUND, 1));
}

void test_should_process_update_nvs_error(void)
{
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_FAIL, 0));
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_FAIL, 1));
    TEST_ASSERT_FALSE(fwmgr_should_process_update(HAL_ERR_INVALID_ARG, 1));
}
