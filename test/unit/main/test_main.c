/**
 * @file test_main.c
 * @brief Unit test runner main entry point
 *
 * Runs all unit tests using the Unity test framework.
 */

#include "unity.h"
#include "mock_helpers.h"
#include <stdlib.h>

/*===========================================================================*/
/* External Test Declarations - Tests with Mocks                              */
/*===========================================================================*/

/* State machine tests (test_fwmgr_state.c) */
extern void test_fwmgr_state_init_no_update(void);
extern void test_fwmgr_state_init_update_pending(void);
extern void test_fwmgr_state_transitions_happy_path(void);
extern void test_fwmgr_state_rollback_on_verify_failure(void);
extern void test_fwmgr_state_rollback_limit(void);

/* Verify tests (test_fwmgr_verify.c) */
extern void test_fwmgr_verify_hash_match(void);
extern void test_fwmgr_verify_hash_mismatch(void);
extern void test_fwmgr_verify_size_mismatch(void);
extern void test_fwmgr_verify_file_not_found(void);

/* Backup tests (test_fwmgr_backup.c) */
extern void test_fwmgr_backup_null_context(void);
extern void test_fwmgr_backup_skip_when_running_from_factory(void);
extern void test_fwmgr_backup_ota0_to_ota1(void);
extern void test_fwmgr_backup_ota1_to_ota0(void);
extern void test_fwmgr_backup_begin_error(void);
extern void test_fwmgr_backup_read_error_aborts(void);
extern void test_fwmgr_backup_write_error_aborts(void);
extern void test_fwmgr_backup_end_error(void);
extern void test_fwmgr_backup_copies_correct_size(void);
extern void test_fwmgr_backup_updates_bytes_processed(void);
extern void test_fwmgr_backup_feeds_watchdog(void);
extern void test_fwmgr_backup_handles_large_partition(void);

/*===========================================================================*/
/* External Test Declarations - Pure Logic (NO mocks, test_fwmgr_logic.c)     */
/*===========================================================================*/

/* Hash comparison */
extern void test_hash_equal_identical_hashes(void);
extern void test_hash_equal_different_hashes(void);
extern void test_hash_equal_last_byte_different(void);
extern void test_hash_equal_null_first(void);
extern void test_hash_equal_null_second(void);
extern void test_hash_equal_both_null(void);
extern void test_hash_equal_all_zeros(void);
extern void test_hash_equal_all_ones(void);

/* Size validation */
extern void test_size_valid_equal(void);
extern void test_size_valid_expected_larger(void);
extern void test_size_valid_actual_larger(void);
extern void test_size_valid_zero(void);
extern void test_size_valid_large_values(void);
extern void test_size_in_range_within(void);
extern void test_size_in_range_at_min(void);
extern void test_size_in_range_at_max(void);
extern void test_size_in_range_below_min(void);
extern void test_size_in_range_above_max(void);
extern void test_size_in_range_zero_allowed(void);

/* Chunk calculations */
extern void test_chunk_count_exact_division(void);
extern void test_chunk_count_with_remainder(void);
extern void test_chunk_count_single_chunk(void);
extern void test_chunk_count_zero_total(void);
extern void test_chunk_count_zero_chunk_size(void);
extern void test_chunk_count_large_firmware(void);
extern void test_chunk_size_first_chunk(void);
extern void test_chunk_size_middle_chunk(void);
extern void test_chunk_size_last_chunk_full(void);
extern void test_chunk_size_last_chunk_partial(void);
extern void test_chunk_size_beyond_end(void);
extern void test_chunk_size_zero_chunk_size(void);
extern void test_chunk_size_single_byte_firmware(void);

/* Partition logic */
extern void test_needs_backup_from_ota0(void);
extern void test_needs_backup_from_ota1(void);
extern void test_needs_backup_from_factory(void);
extern void test_needs_backup_unknown(void);
extern void test_backup_target_from_ota0(void);
extern void test_backup_target_from_ota1(void);
extern void test_backup_target_from_factory(void);
extern void test_backup_target_unknown(void);
extern void test_update_target_from_factory(void);
extern void test_update_target_from_ota0(void);
extern void test_update_target_from_ota1(void);
extern void test_update_target_unknown(void);
extern void test_is_ota_partition_ota0(void);
extern void test_is_ota_partition_ota1(void);
extern void test_is_ota_partition_factory(void);
extern void test_is_ota_partition_unknown(void);
extern void test_backup_and_update_are_different_when_from_ota(void);
extern void test_double_backup_returns_original(void);

/* State machine logic */
extern void test_is_terminal_state_idle(void);
extern void test_is_terminal_state_reboot(void);
extern void test_is_terminal_state_error(void);
extern void test_is_terminal_state_init(void);
extern void test_is_terminal_state_verify(void);
extern void test_is_terminal_state_backup(void);
extern void test_is_terminal_state_write(void);
extern void test_is_terminal_state_validate(void);
extern void test_is_terminal_state_commit(void);
extern void test_is_terminal_state_rollback(void);
extern void test_rollback_limit_zero_count(void);
extern void test_rollback_limit_below_max(void);
extern void test_rollback_limit_at_max(void);
extern void test_rollback_limit_above_max(void);
extern void test_rollback_limit_max_one(void);
extern void test_rollback_limit_max_zero(void);
extern void test_should_process_update_flag_set(void);
extern void test_should_process_update_flag_not_set(void);
extern void test_should_process_update_flag_other_value(void);
extern void test_should_process_update_not_found(void);
extern void test_should_process_update_nvs_error(void);

/*===========================================================================*/
/* Unity Setup/Teardown                                                       */
/*===========================================================================*/

void setUp(void)
{
    mock_nvs_reset();
    mock_storage_reset();
    mock_ota_reset();
    mock_watchdog_reset();
    mock_gpio_reset();
}

void tearDown(void)
{
}

/*===========================================================================*/
/* Main Entry Point                                                           */
/*===========================================================================*/

void app_main(void)
{
    UNITY_BEGIN();

    /*-----------------------------------------------------------------------*/
    /* Tests WITH mocks (integration-style)                                  */
    /*-----------------------------------------------------------------------*/

    /* State machine */
    RUN_TEST(test_fwmgr_state_init_no_update);
    RUN_TEST(test_fwmgr_state_init_update_pending);
    RUN_TEST(test_fwmgr_state_transitions_happy_path);
    RUN_TEST(test_fwmgr_state_rollback_on_verify_failure);
    RUN_TEST(test_fwmgr_state_rollback_limit);

    /* Verify */
    RUN_TEST(test_fwmgr_verify_hash_match);
    RUN_TEST(test_fwmgr_verify_hash_mismatch);
    RUN_TEST(test_fwmgr_verify_size_mismatch);
    RUN_TEST(test_fwmgr_verify_file_not_found);

    /* Backup */
    RUN_TEST(test_fwmgr_backup_null_context);
    RUN_TEST(test_fwmgr_backup_skip_when_running_from_factory);
    RUN_TEST(test_fwmgr_backup_ota0_to_ota1);
    RUN_TEST(test_fwmgr_backup_ota1_to_ota0);
    RUN_TEST(test_fwmgr_backup_begin_error);
    RUN_TEST(test_fwmgr_backup_read_error_aborts);
    RUN_TEST(test_fwmgr_backup_write_error_aborts);
    RUN_TEST(test_fwmgr_backup_end_error);
    RUN_TEST(test_fwmgr_backup_copies_correct_size);
    RUN_TEST(test_fwmgr_backup_updates_bytes_processed);
    RUN_TEST(test_fwmgr_backup_feeds_watchdog);
    RUN_TEST(test_fwmgr_backup_handles_large_partition);

    /*-----------------------------------------------------------------------*/
    /* Pure logic tests (NO mocks - from fwmgr_logic.c)                      */
    /*-----------------------------------------------------------------------*/

    /* Hash comparison */
    RUN_TEST(test_hash_equal_identical_hashes);
    RUN_TEST(test_hash_equal_different_hashes);
    RUN_TEST(test_hash_equal_last_byte_different);
    RUN_TEST(test_hash_equal_null_first);
    RUN_TEST(test_hash_equal_null_second);
    RUN_TEST(test_hash_equal_both_null);
    RUN_TEST(test_hash_equal_all_zeros);
    RUN_TEST(test_hash_equal_all_ones);

    /* Size validation */
    RUN_TEST(test_size_valid_equal);
    RUN_TEST(test_size_valid_expected_larger);
    RUN_TEST(test_size_valid_actual_larger);
    RUN_TEST(test_size_valid_zero);
    RUN_TEST(test_size_valid_large_values);
    RUN_TEST(test_size_in_range_within);
    RUN_TEST(test_size_in_range_at_min);
    RUN_TEST(test_size_in_range_at_max);
    RUN_TEST(test_size_in_range_below_min);
    RUN_TEST(test_size_in_range_above_max);
    RUN_TEST(test_size_in_range_zero_allowed);

    /* Chunk calculations */
    RUN_TEST(test_chunk_count_exact_division);
    RUN_TEST(test_chunk_count_with_remainder);
    RUN_TEST(test_chunk_count_single_chunk);
    RUN_TEST(test_chunk_count_zero_total);
    RUN_TEST(test_chunk_count_zero_chunk_size);
    RUN_TEST(test_chunk_count_large_firmware);
    RUN_TEST(test_chunk_size_first_chunk);
    RUN_TEST(test_chunk_size_middle_chunk);
    RUN_TEST(test_chunk_size_last_chunk_full);
    RUN_TEST(test_chunk_size_last_chunk_partial);
    RUN_TEST(test_chunk_size_beyond_end);
    RUN_TEST(test_chunk_size_zero_chunk_size);
    RUN_TEST(test_chunk_size_single_byte_firmware);

    /* Partition logic */
    RUN_TEST(test_needs_backup_from_ota0);
    RUN_TEST(test_needs_backup_from_ota1);
    RUN_TEST(test_needs_backup_from_factory);
    RUN_TEST(test_needs_backup_unknown);
    RUN_TEST(test_backup_target_from_ota0);
    RUN_TEST(test_backup_target_from_ota1);
    RUN_TEST(test_backup_target_from_factory);
    RUN_TEST(test_backup_target_unknown);
    RUN_TEST(test_update_target_from_factory);
    RUN_TEST(test_update_target_from_ota0);
    RUN_TEST(test_update_target_from_ota1);
    RUN_TEST(test_update_target_unknown);
    RUN_TEST(test_is_ota_partition_ota0);
    RUN_TEST(test_is_ota_partition_ota1);
    RUN_TEST(test_is_ota_partition_factory);
    RUN_TEST(test_is_ota_partition_unknown);
    RUN_TEST(test_backup_and_update_are_different_when_from_ota);
    RUN_TEST(test_double_backup_returns_original);

    /* State machine logic */
    RUN_TEST(test_is_terminal_state_idle);
    RUN_TEST(test_is_terminal_state_reboot);
    RUN_TEST(test_is_terminal_state_error);
    RUN_TEST(test_is_terminal_state_init);
    RUN_TEST(test_is_terminal_state_verify);
    RUN_TEST(test_is_terminal_state_backup);
    RUN_TEST(test_is_terminal_state_write);
    RUN_TEST(test_is_terminal_state_validate);
    RUN_TEST(test_is_terminal_state_commit);
    RUN_TEST(test_is_terminal_state_rollback);
    RUN_TEST(test_rollback_limit_zero_count);
    RUN_TEST(test_rollback_limit_below_max);
    RUN_TEST(test_rollback_limit_at_max);
    RUN_TEST(test_rollback_limit_above_max);
    RUN_TEST(test_rollback_limit_max_one);
    RUN_TEST(test_rollback_limit_max_zero);
    RUN_TEST(test_should_process_update_flag_set);
    RUN_TEST(test_should_process_update_flag_not_set);
    RUN_TEST(test_should_process_update_flag_other_value);
    RUN_TEST(test_should_process_update_not_found);
    RUN_TEST(test_should_process_update_nvs_error);

    int result = UNITY_END();
    exit(result);
}
