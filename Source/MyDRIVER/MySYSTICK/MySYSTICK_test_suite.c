#include "MySYSTICK_test_suite.h"
#include "LPC17xx.h"
#include "MySYSTICK.h"

#if MYSYSTICK_TEST_USE_PRINTF
#include <stdio.h>
#endif

/* Expected bounds matching the clamped MySYSTICK implementation @ SystemCoreClock */
#define EXPECTED_MIN_PRESCALER  ((uint32_t)SystemCoreClock / (uint32_t)MYLIB_MILLISECONDS)
#define EXPECTED_MAX_PRESCALER  (1UL << 24)
#define CUSTOM_RAW_PRESCALER    500000UL  /* 5 ms/tick @ 100 MHz */

/* Bounded polling limits so broken clocks or disabled IRQs fail instead of hanging */
#define MYSYSTICK_TEST_POLL_MAX_ITERS     500000UL
#define MYSYSTICK_TEST_IRQ_WAIT_ITERS     5000000UL

extern void SysTick_Handler(void);

volatile MySYSTICK_test_report_t g_test_report;
static volatile uint32_t g_cb_count = 0UL;
static bool g_ref_timer_ok = false;
static bool g_systick_irq_ok = false;

/* ---------- Hardware helpers & reporting ---------- */

static uint32_t ref_timer_now_us(void) {
    return LPC_TIM0->TC;
}

static bool ref_timer_init_and_check(void) {
    LPC_SC->PCONP |= (1UL << 1);          /* Enable TIMER0 power (PCTIM0) */
    LPC_SC->PCLKSEL0 &= ~(3UL << 2);      /* PCLK_TIMER0 = CCLK / 4 = 25 MHz */
    LPC_TIM0->CTCR = 0x00UL;              /* Timer mode */
    LPC_TIM0->TCR  = (1UL << 1);          /* Reset TC and PC, hold stopped */
    LPC_TIM0->PR   = ((uint32_t)SystemCoreClock / 4UL / 1000000UL) - 1UL; /* 1 tick = 1 us */
    LPC_TIM0->MCR  = 0x00UL;              /* No match interrupts */
    LPC_TIM0->TCR  = 1UL;                 /* Start TIMER0 */

    uint32_t t0 = ref_timer_now_us();
    for (uint32_t i = 0UL; i < MYSYSTICK_TEST_POLL_MAX_ITERS; i++) {
        if (ref_timer_now_us() != t0) {
            return true;
        }
        __ASM("nop");
    }
    return false;
}

static bool ref_timer_wait_us(uint32_t duration_us) {
    if (!g_ref_timer_ok) {
        return false;
    }
    uint32_t start = ref_timer_now_us();
    uint32_t last = start;
    uint32_t stagnant = 0UL;

    while ((uint32_t)(ref_timer_now_us() - start) < duration_us) {
        uint32_t now = ref_timer_now_us();
        if (now == last) {
            if (++stagnant > MYSYSTICK_TEST_POLL_MAX_ITERS) {
                g_ref_timer_ok = false;
                return false;
            }
        } else {
            last = now;
            stagnant = 0UL;
        }
        __ASM("nop");
    }
    return true;
}

static void systick_hw_stop(void) {
    SysTick->CTRL = 0UL;
    SysTick->VAL  = 0UL;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
}

static bool is_systick_configured(uint32_t expected_prescaler) {
    if (expected_prescaler == 0UL || expected_prescaler > (SysTick_LOAD_RELOAD_Msk + 1UL)) {
        return false;
    }
    if ((SysTick->CTRL & SysTick_CTRL_ENABLE_Msk) == 0UL) {
        return false;
    }
    return (SysTick->LOAD == (expected_prescaler - 1UL));
}

static bool check_tolerance(uint32_t actual, uint32_t expected, uint32_t tol) {
    uint32_t diff = (actual >= expected) ? (actual - expected) : (expected - actual);
    return (diff <= tol);
}

static void record_result(MySYSTICK_test_id_t id, const char *name, bool passed,
                          uint32_t expected, uint32_t measured, uint32_t tolerance) {
    g_test_report.results[id].name = name;
    g_test_report.results[id].passed = passed;
    g_test_report.results[id].skipped = false;
    g_test_report.results[id].expected = expected;
    g_test_report.results[id].measured = measured;
    g_test_report.results[id].tolerance = tolerance;
    if (passed) {
        g_test_report.passed_count++;
    } else {
        g_test_report.failed_count++;
    }
#if MYSYSTICK_TEST_USE_PRINTF
    printf("[%s] %s (expected=%lu, measured=%lu, tol=+/-%lu)\r\n",
           passed ? "PASS" : "FAIL", name,
           (unsigned long)expected, (unsigned long)measured, (unsigned long)tolerance);
    fflush(stdout);
#endif
}

static void record_skip(MySYSTICK_test_id_t id, const char *name) {
    g_test_report.results[id].name = name;
    g_test_report.results[id].passed = false;
    g_test_report.results[id].skipped = true;
    g_test_report.results[id].expected = 0UL;
    g_test_report.results[id].measured = 0UL;
    g_test_report.results[id].tolerance = 0UL;
    g_test_report.skipped_count++;
#if MYSYSTICK_TEST_USE_PRINTF
    printf("[SKIP] %s\r\n", name);
    fflush(stdout);
#endif
}

static void test_callback(void) {
    g_cb_count++;
}

/* ---------- Pre-flight checks (prevent hangs in MySYSTICK_wait) ---------- */

static bool preflight_systick_irq_check(void) {
    MySYSTICK_handle_t *h = MySYSTICK_get_handle();
    systick_hw_stop();
    g_cb_count = 0UL;

    MySYSTICK_set_callback(h, test_callback);
    MySYSTICK_set_timescale_unit(h, MYLIB_MILLISECONDS);
    h = MySYSTICK_get_handle();

    if (!is_systick_configured(EXPECTED_MIN_PRESCALER)) {
        MySYSTICK_set_callback(h, NULL);
        systick_hw_stop();
        return false;
    }

    uint32_t t0 = g_ref_timer_ok ? ref_timer_now_us() : 0UL;
    bool fired = false;
    for (uint32_t i = 0UL; i < MYSYSTICK_TEST_IRQ_WAIT_ITERS; i++) {
        if (g_cb_count > 0UL) {
            fired = true;
            break;
        }
        if (g_ref_timer_ok && ((uint32_t)(ref_timer_now_us() - t0) > 20000UL)) {
            break;
        }
        __ASM("nop");
    }

    MySYSTICK_set_callback(h, NULL);
    systick_hw_stop();
    return fired;
}

/* ---------- TEST 1: MySYSTICK_wait (all timescales + custom raw + clamping) ---------- */

static void run_wait_test(MySYSTICK_test_id_t id, const char *name,
                          uint32_t expected_prescaler,
                          uint32_t interval, MyLIB_timescale_t wait_scale,
                          uint32_t expected_us, uint32_t tol_us) {
    if (!g_ref_timer_ok || !g_systick_irq_ok) {
        record_skip(id, name);
        return;
    }

    MySYSTICK_handle_t *h = MySYSTICK_get_handle();
    if (!is_systick_configured(expected_prescaler)) {
        record_result(id, name, false, expected_prescaler, SysTick->LOAD + 1UL, 0UL);
        return;
    }

    uint32_t start = ref_timer_now_us();
    MyLIB_err_t err_wait = MySYSTICK_wait(h, interval, wait_scale);
    uint32_t elapsed = ref_timer_now_us() - start;

    record_result(id, name,
                  (err_wait == MYLIB_OK) && check_tolerance(elapsed, expected_us, tol_us),
                  expected_us, elapsed, tol_us);
}

static void test_wait_suite(void) {
    MySYSTICK_handle_t *h = MySYSTICK_get_handle();
    MyLIB_err_t err_cfg, err_wait;

    /* 1.0 Reconfiguration must de-initialize SysTick */
    systick_hw_stop();
    MySYSTICK_set_callback(h, NULL);
    err_cfg = MySYSTICK_set_timescale_unit(h, MYLIB_MILLISECONDS);
    err_wait = MySYSTICK_wait(h, 10UL, MYLIB_MILLISECONDS);
    bool ok_deinit = (err_cfg == MYLIB_OK) && (err_wait == MYLIB_ERR_NOT_INITIALIZED);

    err_cfg = MySYSTICK_set_timescale_raw(h, CUSTOM_RAW_PRESCALER);
    err_wait = MySYSTICK_wait(h, 10UL, MYLIB_MILLISECONDS);
    ok_deinit = ok_deinit && (err_cfg == MYLIB_OK) && (err_wait == MYLIB_ERR_NOT_INITIALIZED);
    record_result(MYSYSTICK_TEST_WAIT_NOT_INIT_ERR, "wait_returns_not_initialized_after_reconfig",
                  ok_deinit, (uint32_t)MYLIB_ERR_NOT_INITIALIZED, (uint32_t)err_wait, 0UL);

    /* 1.1 MYLIB_SECONDS (clamped down to MAXIMUM_PRESCALER_VALUE = 16777216 -> ~167.77 ms/tick) */
    systick_hw_stop();
    err_cfg = MySYSTICK_set_timescale_unit(h, MYLIB_SECONDS);
    if (err_cfg == MYLIB_OK) {
        run_wait_test(MYSYSTICK_TEST_WAIT_SECONDS, "wait(cfg=SECONDS[clamped], 1s)",
                      EXPECTED_MAX_PRESCALER, 1UL, MYLIB_SECONDS,
                      1000000UL, 175000UL);
    } else {
        record_result(MYSYSTICK_TEST_WAIT_SECONDS, "wait(cfg=SECONDS[clamped], cfg_failed)",
                      false, (uint32_t)MYLIB_OK, (uint32_t)err_cfg, 0UL);
    }

    /* 1.2 MYLIB_MILLISECONDS (1 ms/tick) + cross-scale wait in us */
    systick_hw_stop();
    err_cfg = MySYSTICK_set_timescale_unit(h, MYLIB_MILLISECONDS);
    if (err_cfg == MYLIB_OK) {
        run_wait_test(MYSYSTICK_TEST_WAIT_MILLISECONDS, "wait(cfg=MILLISECONDS, 100ms)",
                      EXPECTED_MIN_PRESCALER, 100UL, MYLIB_MILLISECONDS,
                      100000UL, 2000UL);
        run_wait_test(MYSYSTICK_TEST_WAIT_CROSS_US, "wait(cfg=MILLISECONDS, 50000us)",
                      EXPECTED_MIN_PRESCALER, 50000UL, MYLIB_MICROSECONDS,
                      50000UL, 2000UL);
    } else {
        record_result(MYSYSTICK_TEST_WAIT_MILLISECONDS, "wait(cfg=MILLISECONDS, cfg_failed)",
                      false, (uint32_t)MYLIB_OK, (uint32_t)err_cfg, 0UL);
        record_result(MYSYSTICK_TEST_WAIT_CROSS_US, "wait(cfg=MILLISECONDS, 50000us)",
                      false, (uint32_t)MYLIB_OK, (uint32_t)err_cfg, 0UL);
    }

    /* 1.3 MYLIB_MICROSECONDS (clamped up to MINIMUM_PRESCALER_VALUE = 100000 -> 1 ms/tick) */
    systick_hw_stop();
    err_cfg = MySYSTICK_set_timescale_unit(h, MYLIB_MICROSECONDS);
    if (err_cfg == MYLIB_OK) {
        run_wait_test(MYSYSTICK_TEST_WAIT_MICROSECONDS, "wait(cfg=MICROSECONDS[clamped], 50000us)",
                      EXPECTED_MIN_PRESCALER, 50000UL, MYLIB_MICROSECONDS,
                      50000UL, 2000UL);
    } else {
        record_result(MYSYSTICK_TEST_WAIT_MICROSECONDS, "wait(cfg=MICROSECONDS[clamped], cfg_failed)",
                      false, (uint32_t)MYLIB_OK, (uint32_t)err_cfg, 0UL);
    }

    /* 1.4 Custom raw prescaler (500000 cycles = 5 ms/tick) */
    systick_hw_stop();
    err_cfg = MySYSTICK_set_timescale_raw(h, CUSTOM_RAW_PRESCALER);
    if (err_cfg == MYLIB_OK) {
        run_wait_test(MYSYSTICK_TEST_WAIT_CUSTOM_RAW_MS, "wait(cfg=RAW_5ms, 50ms)",
                      CUSTOM_RAW_PRESCALER, 50UL, MYLIB_MILLISECONDS,
                      50000UL, 6000UL);
        run_wait_test(MYSYSTICK_TEST_WAIT_CUSTOM_RAW_US, "wait(cfg=RAW_5ms, 25000us)",
                      CUSTOM_RAW_PRESCALER, 25000UL, MYLIB_MICROSECONDS,
                      25000UL, 6000UL);
    } else {
        record_result(MYSYSTICK_TEST_WAIT_CUSTOM_RAW_MS, "wait(cfg=RAW_5ms, cfg_failed)",
                      false, (uint32_t)MYLIB_OK, (uint32_t)err_cfg, 0UL);
        record_result(MYSYSTICK_TEST_WAIT_CUSTOM_RAW_US, "wait(cfg=RAW_5ms, 25000us)",
                      false, (uint32_t)MYLIB_OK, (uint32_t)err_cfg, 0UL);
    }

    /* 1.5 Verify raw prescaler clamping bounds */
    systick_hw_stop();
    err_cfg = MySYSTICK_set_timescale_raw(h, 100UL);
    h = MySYSTICK_get_handle();
    record_result(MYSYSTICK_TEST_RAW_CLAMP_MIN, "set_timescale_raw_clamps_to_min",
                  (err_cfg == MYLIB_OK) && is_systick_configured(EXPECTED_MIN_PRESCALER),
                  EXPECTED_MIN_PRESCALER, SysTick->LOAD + 1UL, 0UL);

    systick_hw_stop();
    err_cfg = MySYSTICK_set_timescale_raw(h, 50000000UL);
    h = MySYSTICK_get_handle();
    record_result(MYSYSTICK_TEST_RAW_CLAMP_MAX, "set_timescale_raw_clamps_to_max",
                  (err_cfg == MYLIB_OK) && is_systick_configured(EXPECTED_MAX_PRESCALER),
                  EXPECTED_MAX_PRESCALER, SysTick->LOAD + 1UL, 0UL);
    systick_hw_stop();
}

/* ---------- TEST 2: Callback ---------- */

static void test_callback_suite(void) {
    MySYSTICK_handle_t *h = MySYSTICK_get_handle();
    MyLIB_err_t err;

    systick_hw_stop();
    g_cb_count = 0UL;

    err = MySYSTICK_set_callback(h, test_callback);
    MySYSTICK_set_timescale_unit(h, MYLIB_MILLISECONDS);

    /* 2.1 Callback must not be called when uninitialized */
    SysTick_Handler();
    record_result(MYSYSTICK_TEST_CB_NO_CALL_BEFORE_INIT, "callback_not_invoked_when_not_init",
                  (err == MYLIB_OK) && (g_cb_count == 0UL), 0UL, g_cb_count, 0UL);

    if (!g_ref_timer_ok || !g_systick_irq_ok) {
        record_skip(MYSYSTICK_TEST_CB_ACTIVE, "callback_count_in_50ms_at_1ms_tick");
        record_skip(MYSYSTICK_TEST_CB_DISABLED_NULL, "callback_disabled_with_NULL");
        return;
    }

    /* 2.2 Active callback count over 50 ms at 1 ms/tick */
    h = MySYSTICK_get_handle();
    if (!ref_timer_wait_us(50000UL)) {
        record_result(MYSYSTICK_TEST_CB_ACTIVE, "callback_count_in_50ms_at_1ms_tick(timer_stalled)",
                      false, 50UL, g_cb_count, 2UL);
        record_skip(MYSYSTICK_TEST_CB_DISABLED_NULL, "callback_disabled_with_NULL");
        return;
    }
    uint32_t count_on = g_cb_count;
    record_result(MYSYSTICK_TEST_CB_ACTIVE, "callback_count_in_50ms_at_1ms_tick",
                  check_tolerance(count_on, 50UL, 2UL), 50UL, count_on, 2UL);

    /* 2.3 Disabling callback with NULL stops increments */
    err = MySYSTICK_set_callback(h, NULL);
    uint32_t count_before_off = g_cb_count;
    if (!ref_timer_wait_us(20000UL)) {
        record_result(MYSYSTICK_TEST_CB_DISABLED_NULL, "callback_disabled_with_NULL(timer_stalled)",
                      false, 0UL, g_cb_count - count_before_off, 0UL);
        return;
    }
    uint32_t delta = g_cb_count - count_before_off;
    record_result(MYSYSTICK_TEST_CB_DISABLED_NULL, "callback_disabled_with_NULL",
                  (err == MYLIB_OK) && (delta == 0UL), 0UL, delta, 0UL);
    systick_hw_stop();
}

/* ---------- TEST 3: MySYSTICK_get_time (all timescales) ---------- */

static void test_get_time_suite(void) {
    MySYSTICK_handle_t *h = MySYSTICK_get_handle();

    /* 3.0 De-initialized: get_time must return 0 */
    systick_hw_stop();
    MySYSTICK_set_callback(h, NULL);
    MySYSTICK_set_timescale_unit(h, MYLIB_MILLISECONDS);
    uint32_t t_uninit = MySYSTICK_get_time(h, MYLIB_MILLISECONDS);
    record_result(MYSYSTICK_TEST_GETTIME_NOT_INIT_ZERO, "get_time_returns_0_when_not_init",
                  (t_uninit == 0UL), 0UL, t_uninit, 0UL);

    if (!g_ref_timer_ok || !g_systick_irq_ok) {
        record_skip(MYSYSTICK_TEST_GETTIME_FROM_MS_SEC, "get_time(cfg=ms -> SECONDS)");
        record_skip(MYSYSTICK_TEST_GETTIME_FROM_MS_MS, "get_time(cfg=ms -> MILLISECONDS)");
        record_skip(MYSYSTICK_TEST_GETTIME_FROM_MS_US, "get_time(cfg=ms -> MICROSECONDS)");
        record_skip(MYSYSTICK_TEST_GETTIME_CFG_SECONDS, "get_time(cfg=SECONDS[clamped] -> s/ms/us)");
        record_skip(MYSYSTICK_TEST_GETTIME_CFG_MICROSECONDS, "get_time(cfg=MICROSECONDS[clamped] -> us/ms/s)");
        return;
    }

    /* 3.1 Reading SECONDS, MILLISECONDS, MICROSECONDS (configured at 1 ms/tick) */
    h = MySYSTICK_get_handle();
    if (is_systick_configured(EXPECTED_MIN_PRESCALER)) {
        uint32_t t_start = ref_timer_now_us();
        if (!ref_timer_wait_us(1100000UL)) {
            record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_SEC, "get_time(cfg=ms -> SECONDS, timer_stalled)", false, 1UL, 0UL, 0UL);
            record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_MS, "get_time(cfg=ms -> MILLISECONDS, timer_stalled)", false, 1100UL, 0UL, 5UL);
            record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_US, "get_time(cfg=ms -> MICROSECONDS, timer_stalled)", false, 1100000UL, 0UL, 5000UL);
            return;
        }
        uint32_t t_s  = MySYSTICK_get_time(h, MYLIB_SECONDS);
        uint32_t t_ms = MySYSTICK_get_time(h, MYLIB_MILLISECONDS);
        uint32_t t_us = MySYSTICK_get_time(h, MYLIB_MICROSECONDS);
        uint32_t elapsed_us = ref_timer_now_us() - t_start;

        record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_SEC, "get_time(cfg=ms -> SECONDS)",
                      (t_s == (elapsed_us / 1000000UL)),
                      elapsed_us / 1000000UL, t_s, 0UL);
        record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_MS, "get_time(cfg=ms -> MILLISECONDS)",
                      check_tolerance(t_ms, elapsed_us / 1000UL, 5UL),
                      elapsed_us / 1000UL, t_ms, 5UL);
        record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_US, "get_time(cfg=ms -> MICROSECONDS)",
                      check_tolerance(t_us, elapsed_us, 5000UL),
                      elapsed_us, t_us, 5000UL);
    } else {
        record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_SEC, "get_time(cfg=ms, init_failed)", false, EXPECTED_MIN_PRESCALER, SysTick->LOAD + 1UL, 0UL);
        record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_MS, "get_time(cfg=ms, init_failed)", false, EXPECTED_MIN_PRESCALER, SysTick->LOAD + 1UL, 0UL);
        record_result(MYSYSTICK_TEST_GETTIME_FROM_MS_US, "get_time(cfg=ms, init_failed)", false, EXPECTED_MIN_PRESCALER, SysTick->LOAD + 1UL, 0UL);
    }

    /* 3.2 Configured with MYLIB_SECONDS (clamped to ~167.77 ms/tick) */
    systick_hw_stop();
    MySYSTICK_set_timescale_unit(h, MYLIB_SECONDS);
    h = MySYSTICK_get_handle();
    if (is_systick_configured(EXPECTED_MAX_PRESCALER)) {
        uint32_t t_start = ref_timer_now_us();
        if (!ref_timer_wait_us(1100000UL)) {
            record_result(MYSYSTICK_TEST_GETTIME_CFG_SECONDS, "get_time(cfg=SECONDS[clamped], timer_stalled)",
                          false, 1100000UL, 0UL, 175000UL);
            return;
        }
        uint32_t t_s  = MySYSTICK_get_time(h, MYLIB_SECONDS);
        uint32_t t_ms = MySYSTICK_get_time(h, MYLIB_MILLISECONDS);
        uint32_t t_us = MySYSTICK_get_time(h, MYLIB_MICROSECONDS);
        uint32_t elapsed_us = ref_timer_now_us() - t_start;

        bool ok = (t_s == (elapsed_us / 1000000UL)) &&
                  check_tolerance(t_ms, elapsed_us / 1000UL, 175UL) &&
                  check_tolerance(t_us, elapsed_us, 175000UL);
        record_result(MYSYSTICK_TEST_GETTIME_CFG_SECONDS, "get_time(cfg=SECONDS[clamped] -> s/ms/us)",
                      ok, elapsed_us, t_us, 175000UL);
    } else {
        record_result(MYSYSTICK_TEST_GETTIME_CFG_SECONDS, "get_time(cfg=SECONDS[clamped], init_failed)",
                      false, EXPECTED_MAX_PRESCALER, SysTick->LOAD + 1UL, 0UL);
    }

    /* 3.3 Configured with MYLIB_MICROSECONDS (clamped to 1 ms/tick) */
    systick_hw_stop();
    MySYSTICK_set_timescale_unit(h, MYLIB_MICROSECONDS);
    h = MySYSTICK_get_handle();
    if (is_systick_configured(EXPECTED_MIN_PRESCALER)) {
        uint32_t t_start = ref_timer_now_us();
        if (!ref_timer_wait_us(50000UL)) {
            record_result(MYSYSTICK_TEST_GETTIME_CFG_MICROSECONDS, "get_time(cfg=MICROSECONDS[clamped], timer_stalled)",
                          false, 50000UL, 0UL, 2000UL);
            return;
        }
        uint32_t t_us = MySYSTICK_get_time(h, MYLIB_MICROSECONDS);
        uint32_t t_ms = MySYSTICK_get_time(h, MYLIB_MILLISECONDS);
        uint32_t t_s  = MySYSTICK_get_time(h, MYLIB_SECONDS);
        uint32_t elapsed_us = ref_timer_now_us() - t_start;

        bool ok = check_tolerance(t_us, elapsed_us, 2000UL) &&
                  check_tolerance(t_ms, elapsed_us / 1000UL, 2UL) &&
                  (t_s == (elapsed_us / 1000000UL));
        record_result(MYSYSTICK_TEST_GETTIME_CFG_MICROSECONDS, "get_time(cfg=MICROSECONDS[clamped] -> us/ms/s)",
                      ok, elapsed_us, t_us, 2000UL);
    } else {
        record_result(MYSYSTICK_TEST_GETTIME_CFG_MICROSECONDS, "get_time(cfg=MICROSECONDS[clamped], init_failed)",
                      false, EXPECTED_MIN_PRESCALER, SysTick->LOAD + 1UL, 0UL);
    }
    systick_hw_stop();
}

/* ---------- Entry point ---------- */

void MySYSTICK_run_test_suite(void) {
    for (uint32_t i = 0UL; i < (uint32_t)MYSYSTICK_TEST_COUNT; i++) {
        g_test_report.results[i].name = "";
        g_test_report.results[i].passed = false;
        g_test_report.results[i].skipped = false;
        g_test_report.results[i].expected = 0UL;
        g_test_report.results[i].measured = 0UL;
        g_test_report.results[i].tolerance = 0UL;
    }
    g_test_report.passed_count = 0UL;
    g_test_report.failed_count = 0UL;
    g_test_report.skipped_count = 0UL;
    g_cb_count = 0UL;

    g_ref_timer_ok = ref_timer_init_and_check();
    record_result(MYSYSTICK_TEST_PREFLIGHT_REF_TIMER, "preflight_timer0_advancing",
                  g_ref_timer_ok, 1UL, g_ref_timer_ok ? 1UL : 0UL, 0UL);

    g_systick_irq_ok = preflight_systick_irq_check();
    record_result(MYSYSTICK_TEST_PREFLIGHT_SYSTICK_IRQ, "preflight_systick_irq_firing",
                  g_systick_irq_ok, 1UL, g_systick_irq_ok ? 1UL : 0UL, 0UL);

    test_wait_suite();
    test_callback_suite();
    test_get_time_suite();

    systick_hw_stop();

#if MYSYSTICK_TEST_USE_PRINTF
    printf("DONE: passed=%lu, failed=%lu, skipped=%lu\r\n",
           (unsigned long)g_test_report.passed_count,
           (unsigned long)g_test_report.failed_count,
           (unsigned long)g_test_report.skipped_count);
    fflush(stdout);
#endif
}