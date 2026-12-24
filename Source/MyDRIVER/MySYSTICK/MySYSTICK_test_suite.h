#pragma once
#include <stdint.h>
#include <stdbool.h>

/* Leave at 0 unless printf is already retargeted (UART/ITM/semihosting);
 * calling printf without working retargeting can hang on the first test. */
#ifndef MYSYSTICK_TEST_USE_PRINTF
#define MYSYSTICK_TEST_USE_PRINTF       1
#endif

typedef enum {
    MYSYSTICK_TEST_PREFLIGHT_REF_TIMER = 0,
    MYSYSTICK_TEST_PREFLIGHT_SYSTICK_IRQ,
    MYSYSTICK_TEST_WAIT_NOT_INIT_ERR,
    MYSYSTICK_TEST_WAIT_SECONDS,
    MYSYSTICK_TEST_WAIT_MILLISECONDS,
    MYSYSTICK_TEST_WAIT_CROSS_US,
    MYSYSTICK_TEST_WAIT_MICROSECONDS,
    MYSYSTICK_TEST_WAIT_CUSTOM_RAW_MS,
    MYSYSTICK_TEST_WAIT_CUSTOM_RAW_US,
    MYSYSTICK_TEST_RAW_CLAMP_MIN,
    MYSYSTICK_TEST_RAW_CLAMP_MAX,
    MYSYSTICK_TEST_CB_NO_CALL_BEFORE_INIT,
    MYSYSTICK_TEST_CB_ACTIVE,
    MYSYSTICK_TEST_CB_DISABLED_NULL,
    MYSYSTICK_TEST_GETTIME_NOT_INIT_ZERO,
    MYSYSTICK_TEST_GETTIME_FROM_MS_SEC,
    MYSYSTICK_TEST_GETTIME_FROM_MS_MS,
    MYSYSTICK_TEST_GETTIME_FROM_MS_US,
    MYSYSTICK_TEST_GETTIME_CFG_SECONDS,
    MYSYSTICK_TEST_GETTIME_CFG_MICROSECONDS,
    MYSYSTICK_TEST_COUNT
} MySYSTICK_test_id_t;

typedef struct {
    const char *name;
    bool passed;
    bool skipped;
    uint32_t expected;
    uint32_t measured;
    uint32_t tolerance;
} MySYSTICK_test_result_t;

typedef struct {
    uint32_t passed_count;
    uint32_t failed_count;
    uint32_t skipped_count;
    MySYSTICK_test_result_t results[MYSYSTICK_TEST_COUNT];
} MySYSTICK_test_report_t;

extern volatile MySYSTICK_test_report_t g_test_report;

void MySYSTICK_run_test_suite(void);