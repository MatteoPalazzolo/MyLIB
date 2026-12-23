#pragma once
#include <stdint.h>
#include <stdbool.h>

/* Leave at 0 unless printf is already retargeted (UART/ITM/semihosting);
 * calling printf without working retargeting can hang on the first test. */
#ifndef TEST_USE_PRINTF
#define TEST_USE_PRINTF       1
#endif

typedef enum {
    TEST_PREFLIGHT_REF_TIMER = 0,
    TEST_PREFLIGHT_SYSTICK_IRQ,
    TEST_WAIT_NOT_INIT_ERR,
    TEST_WAIT_SECONDS,
    TEST_WAIT_MILLISECONDS,
    TEST_WAIT_CROSS_US,
    TEST_WAIT_MICROSECONDS,
    TEST_WAIT_CUSTOM_RAW_MS,
    TEST_WAIT_CUSTOM_RAW_US,
    TEST_RAW_CLAMP_MIN,
    TEST_RAW_CLAMP_MAX,
    TEST_CB_NO_CALL_BEFORE_INIT,
    TEST_CB_ACTIVE,
    TEST_CB_DISABLED_NULL,
    TEST_GETTIME_NOT_INIT_ZERO,
    TEST_GETTIME_FROM_MS_SEC,
    TEST_GETTIME_FROM_MS_MS,
    TEST_GETTIME_FROM_MS_US,
    TEST_GETTIME_CFG_SECONDS,
    TEST_GETTIME_CFG_MICROSECONDS,
    TEST_COUNT
} TestId_t;

typedef struct {
    const char *name;
    bool passed;
    bool skipped;
    uint32_t expected;
    uint32_t measured;
    uint32_t tolerance;
} TestResult_t;

typedef struct {
    uint32_t passed_count;
    uint32_t failed_count;
    uint32_t skipped_count;
    TestResult_t results[TEST_COUNT];
} TestReport_t;

extern volatile TestReport_t g_test_report;

void MySYSTICK_run_test_suite(void);