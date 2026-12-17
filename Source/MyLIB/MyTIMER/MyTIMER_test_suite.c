#include "MyTIMER.h"
#include "LPC17xx.h"   // Provides ITM_SendChar()
#include <stdbool.h>
#include <stdint.h>

/* Timeout loop count (tune based on SystemCoreClock; ~100ms-500ms at 100MHz) */
#define TEST_TIMEOUT_LOOPS    (5000000UL)

/* --- Test Runner Macro --- */
#define RUN_TEST(test_fn) do {          \
    if ((test_fn)()) {                  \
        ITM_SendChar('S');              \
    } else {                            \
        ITM_SendChar('F');              \
    }                                   \
} while (0)

/* --- Shared ISR Test State --- */
static volatile uint32_t g_cb_count_0 = 0;
static volatile uint32_t g_cb_count_1 = 0;
static volatile MyTIMER_match_id_t g_last_int_id = INTERRUPT_0;
static volatile bool g_order_ok = false;

static void cb_counter_0(MyTIMER_handle_t *handle, MyTIMER_match_id_t id) {
    (void)handle;
    g_last_int_id = id;
    g_cb_count_0++;
}

static void cb_counter_1(MyTIMER_handle_t *handle, MyTIMER_match_id_t id) {
    (void)handle;
    if (g_cb_count_0 > 0) {
        g_order_ok = true; // INTERRUPT_0 fired before INTERRUPT_1
    }
    g_last_int_id = id;
    g_cb_count_1++;
}

static void busy_delay(uint32_t loops) {
    for (volatile uint32_t i = 0; i < loops; i++) {
        __NOP();
    }
}

/* =========================================================================
 * Test 1: Handle retrieval & invalid argument validation
 * ========================================================================= */
static bool test_validation(void) {
    if (MyTIMER_get_handle((MyTIMER_id_t)-1) != NULL) return false;
    if (MyTIMER_get_handle((MyTIMER_id_t)MYTIMER_NUM_TIMERS) != NULL) return false;

    MyTIMER_handle_t *t0 = MyTIMER_get_handle(TIMER_0);
    if (t0 == NULL) return false;

    /* Invalid divider */
    if (MyTIMER_init_timescale(t0, MILLISECONDS, (MyTIMER_divider_t)99) != MYLIB_ERR_INVALID_ARG) {
        return false;
    }

    /* Invalid interrupt ID */
    if (MyTIMER_init_match(t0, (MyTIMER_match_id_t)MYTIMER_NUM_INTERRUPTS, 10, GENERATE_INTERRUPT) != MYLIB_ERR_INVALID_ARG) {
        return false;
    }

    /* Invalid flags (> 0x7) */
    if (MyTIMER_init_match(t0, INTERRUPT_0, 10, 0x08) != MYLIB_ERR_INVALID_ARG) {
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 2: One-shot timer (GENERATE_INTERRUPT | STOP_AFTER) on TIMER_0
 * ========================================================================= */
static bool test_oneshot(void) {
    MyTIMER_handle_t *t0 = MyTIMER_get_handle(TIMER_0);
    if (t0 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_init_timescale(t0, MILLISECONDS, FORTH) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t0, INTERRUPT_0, 10, GENERATE_INTERRUPT | STOP_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t0, INTERRUPT_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t0) != MYLIB_OK) return false;

    /* Wait for the single interrupt */
    uint32_t timeout = TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 == 0 && --timeout > 0) {}
    if (g_cb_count_0 != 1) return false;

    /* Wait a bit longer to verify it actually stopped and does not re-fire */
    busy_delay(TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != 1) return false;

    return true;
}

/* =========================================================================
 * Test 3: Periodic timer (GENERATE_INTERRUPT | RESET_AFTER) + Stop on TIMER_1
 * ========================================================================= */
static bool test_periodic_and_stop(void) {
    MyTIMER_handle_t *t1 = MyTIMER_get_handle(TIMER_1);
    if (t1 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_init_timescale(t1, MILLISECONDS, FORTH) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t1, INTERRUPT_0, 5, GENERATE_INTERRUPT | RESET_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t1, INTERRUPT_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t1) != MYLIB_OK) return false;

    /* Wait for at least 3 periodic interrupts */
    uint32_t timeout = TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 < 3 && --timeout > 0) {}
    if (g_cb_count_0 < 3) {
        MyTIMER_stop(t1);
        return false;
    }

    /* Stop and verify no further interrupts fire */
    if (MyTIMER_stop(t1) != MYLIB_OK) return false;
    uint32_t count_after_stop = g_cb_count_0;

    busy_delay(TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != count_after_stop) return false;

    return true;
}

/* =========================================================================
 * Test 4: Pause and Resume on TIMER_2
 * ========================================================================= */
static bool test_pause_and_resume(void) {
    MyTIMER_handle_t *t2 = MyTIMER_get_handle(TIMER_2);
    if (t2 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_init_timescale(t2, MILLISECONDS, FORTH) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t2, INTERRUPT_0, 5, GENERATE_INTERRUPT | RESET_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t2, INTERRUPT_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t2) != MYLIB_OK) return false;

    /* Wait for 1st tick, then pause */
    uint32_t timeout = TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 < 1 && --timeout > 0) {}
    if (g_cb_count_0 < 1) {
        MyTIMER_stop(t2);
        return false;
    }

    if (MyTIMER_pause(t2) != MYLIB_OK) return false;
    uint32_t count_while_paused = g_cb_count_0;

    /* Verify count does not change while paused */
    busy_delay(TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != count_while_paused) {
        MyTIMER_stop(t2);
        return false;
    }

    /* Resume and verify it fires again */
    if (MyTIMER_resume(t2) != MYLIB_OK) return false;
    timeout = TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 <= count_while_paused && --timeout > 0) {}

    MyTIMER_stop(t2);
    return (g_cb_count_0 > count_while_paused);
}

/* =========================================================================
 * Test 5: Multiple Match Registers (INTERRUPT_0 and INTERRUPT_1) on TIMER_3
 * ========================================================================= */
static bool test_multiple_match_channels(void) {
    MyTIMER_handle_t *t3 = MyTIMER_get_handle(TIMER_3);
    if (t3 == NULL) return false;

    g_cb_count_0 = 0;
    g_cb_count_1 = 0;
    g_order_ok = false;

    if (MyTIMER_init_timescale(t3, MILLISECONDS, FORTH) != MYLIB_OK) return false;

    /* INTERRUPT_0 fires at 5ms (interrupt only), INTERRUPT_1 fires at 12ms (interrupt + stop) */
    if (MyTIMER_init_match(t3, INTERRUPT_0, 5, GENERATE_INTERRUPT) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t3, INTERRUPT_1, 12, GENERATE_INTERRUPT | STOP_AFTER) != MYLIB_OK) return false;

    if (MyTIMER_set_match_callback(t3, INTERRUPT_0, cb_counter_0) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t3, INTERRUPT_1, cb_counter_1) != MYLIB_OK) return false;

    if (MyTIMER_start(t3) != MYLIB_OK) return false;

    uint32_t timeout = TEST_TIMEOUT_LOOPS;
    while (g_cb_count_1 == 0 && --timeout > 0) {}

    MyTIMER_stop(t3);
    return (g_cb_count_0 == 1 && g_cb_count_1 == 1 && g_order_ok);
}

/* =========================================================================
 * Entry point to run the full suite
 * ========================================================================= */
void MyTIMER_run_test_suite(void) {
    RUN_TEST(test_validation);
    RUN_TEST(test_oneshot);
    RUN_TEST(test_periodic_and_stop);
    RUN_TEST(test_pause_and_resume);
    RUN_TEST(test_multiple_match_channels);
    ITM_SendChar('\n');
}