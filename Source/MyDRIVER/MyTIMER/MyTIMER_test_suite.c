#include "MyTIMER_test_suite.h"
#include "MyTIMER.h"
#include "LPC17xx.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Timeout loop count (tarare in base a SystemCoreClock; ~100ms-500ms a 100MHz) */
#define MYTIMER_TEST_TIMEOUT_LOOPS    (5000000UL)

/* --- Test Runner Macro --- */
#define MYTIMER_RUN_TEST(test_fn) do {                        \
    printf("[RUN ] %s\n", #test_fn);                  \
    if ((test_fn)()) {                                \
        passed++;                                     \
        printf("[PASS] %s\n", #test_fn);              \
    } else {                                          \
        failed++;                                     \
        printf("[FAIL] %s\n", #test_fn);              \
    }                                                 \
} while (0)

/* --- Shared ISR Test State (nessuna printf dentro le ISR) --- */
static volatile uint32_t g_cb_count_0 = 0;
static volatile uint32_t g_cb_count_1 = 0;
static volatile bool g_order_ok = false;

static void cb_counter_0(void) {
    g_cb_count_0++;
}

static void cb_counter_1(void) {
    if (g_cb_count_0 > 0) {
        g_order_ok = true; // MYTIMER_MATCH_0 fired before MYTIMER_MATCH_1
    }
    g_cb_count_1++;
}

static void busy_delay(uint32_t loops) {
    for (volatile uint32_t i = 0; i < loops; i++) {
        __NOP();
    }
}

/* =========================================================================
 * Test 1: Handle retrieval, initial state & invalid argument validation
 * ========================================================================= */
static bool test_validation(void) {
    if (MyTIMER_get_handle((MyTIMER_id_t)-1) != NULL) {
        printf("  [ERR] get_handle(-1) != NULL\n");
        return false;
    }
    if (MyTIMER_get_handle((MyTIMER_id_t)MYTIMER_NUM_TIMERS) != NULL) {
        printf("  [ERR] get_handle(MYTIMER_NUM_TIMERS) != NULL\n");
        return false;
    }

    MyTIMER_handle_t *t0 = MyTIMER_get_handle(MYTIMER_ID_0);
    if (t0 == NULL) {
        printf("  [ERR] get_handle(MYTIMER_ID_0) == NULL\n");
        return false;
    }

    MyTIMER_state_t st = MyTIMER_get_state(t0);
    if (!st.initialized || st.running) {
        printf("  [ERR] stato iniziale errato: initialized=%d running=%d\n",
               (int)st.initialized, (int)st.running);
        return false;
    }

    /* Invalid divider */
    if (MyTIMER_set_timescale_unit(t0, MYLIB_MILLISECONDS, (MyTIMER_divider_t)99) != MYLIB_ERR_INVALID_ARG) {
        printf("  [ERR] set_timescale_unit ha accettato un divider non valido\n");
        return false;
    }
    if (MyTIMER_set_timescale_raw(t0, 1000U, (MyTIMER_divider_t)99) != MYLIB_ERR_INVALID_ARG) {
        printf("  [ERR] set_timescale_raw ha accettato un divider non valido\n");
        return false;
    }

    /* Invalid match ID */
    if (MyTIMER_init_match(t0, (MyTIMER_match_id_t)-1, 10, MYTIMER_GENERATE_INTERRUPT) != MYLIB_ERR_INVALID_ARG ||
        MyTIMER_init_match(t0, (MyTIMER_match_id_t)MYTIMER_NUM_INTERRUPTS, 10, MYTIMER_GENERATE_INTERRUPT) != MYLIB_ERR_INVALID_ARG) {
        printf("  [ERR] init_match ha accettato un match_id non valido\n");
        return false;
    }

    /* Invalid flags (> 0x7) */
    if (MyTIMER_init_match(t0, MYTIMER_MATCH_0, 10, 0x08) != MYLIB_ERR_INVALID_ARG) {
        printf("  [ERR] init_match ha accettato flags non validi (0x08)\n");
        return false;
    }

    /* Invalid match ID for callback */
    if (MyTIMER_set_match_callback(t0, (MyTIMER_match_id_t)-1, cb_counter_0) != MYLIB_ERR_INVALID_ARG ||
        MyTIMER_set_match_callback(t0, (MyTIMER_match_id_t)MYTIMER_NUM_INTERRUPTS, cb_counter_0) != MYLIB_ERR_INVALID_ARG) {
        printf("  [ERR] set_match_callback ha accettato un match_id non valido\n");
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 2: One-shot timer (MYTIMER_GENERATE_INTERRUPT | MYTIMER_STOP_AFTER) on MYTIMER_ID_0
 * ========================================================================= */
static bool test_oneshot(void) {
    MyTIMER_handle_t *t0 = MyTIMER_get_handle(MYTIMER_ID_0);
    if (t0 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_set_timescale_unit(t0, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FOURTH) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t0, MYTIMER_MATCH_0, 10, MYTIMER_GENERATE_INTERRUPT | MYTIMER_STOP_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t0, MYTIMER_MATCH_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t0) != MYLIB_OK) return false;
    if (!MyTIMER_get_state(t0).running) {
        printf("  [ERR] running=false dopo MyTIMER_start\n");
        MyTIMER_stop(t0);
        return false;
    }

    /* Attende il singolo interrupt */
    uint32_t timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 == 0 && --timeout > 0) {}
    if (g_cb_count_0 != 1) {
        printf("  [ERR] match one-shot errato: count=%lu\n",
               (unsigned long)g_cb_count_0);
        MyTIMER_stop(t0);
        return false;
    }

    if (MyTIMER_get_state(t0).running) {
        printf("  [ERR] il timer risulta ancora in esecuzione dopo MYTIMER_STOP_AFTER\n");
        MyTIMER_stop(t0);
        return false;
    }

    /* Verifica che non scatti di nuovo (e che IR sia stato pulito) */
    busy_delay(MYTIMER_TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != 1) {
        printf("  [ERR] interrupt ripetuto dopo one-shot: count=%lu\n",
               (unsigned long)g_cb_count_0);
        MyTIMER_stop(t0);
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 3: Periodic timer (MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER) + Stop on MYTIMER_ID_1
 * ========================================================================= */
static bool test_periodic_and_stop(void) {
    MyTIMER_handle_t *t1 = MyTIMER_get_handle(MYTIMER_ID_1);
    if (t1 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_set_timescale_unit(t1, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FOURTH) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t1, MYTIMER_MATCH_0, 5, MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t1, MYTIMER_MATCH_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t1) != MYLIB_OK) return false;

    /* Attende almeno 3 interrupt periodici */
    uint32_t timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 < 3 && --timeout > 0) {}
    if (g_cb_count_0 < 3) {
        printf("  [ERR] timeout periodico: count=%lu (< 3)\n", (unsigned long)g_cb_count_0);
        MyTIMER_stop(t1);
        return false;
    }

    /* Stop e verifica che non ci siano altri interrupt */
    if (MyTIMER_stop(t1) != MYLIB_OK) return false;
    if (MyTIMER_get_state(t1).running) {
        printf("  [ERR] running=true dopo MyTIMER_stop\n");
        return false;
    }

    uint32_t count_after_stop = g_cb_count_0;
    busy_delay(MYTIMER_TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != count_after_stop) {
        printf("  [ERR] interrupt ricevuti dopo stop: %lu -> %lu\n",
               (unsigned long)count_after_stop, (unsigned long)g_cb_count_0);
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 4: Stop (pause, NO RESET) and Start (resume, NO RESET) on MYTIMER_ID_2
 * ========================================================================= */
static bool test_pause_and_resume(void) {
    MyTIMER_handle_t *t2 = MyTIMER_get_handle(MYTIMER_ID_2);
    if (t2 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_set_timescale_unit(t2, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FOURTH) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t2, MYTIMER_MATCH_0, 5, MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t2, MYTIMER_MATCH_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t2) != MYLIB_OK) return false;

    /* Attende il primo tick, poi mette in pausa con MyTIMER_stop (NO RESET) */
    uint32_t timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 < 1 && --timeout > 0) {}
    if (g_cb_count_0 < 1) {
        printf("  [ERR] timeout attesa primo tick\n");
        MyTIMER_stop(t2);
        return false;
    }

    if (MyTIMER_stop(t2) != MYLIB_OK) return false;
    if (MyTIMER_get_state(t2).running) {
        printf("  [ERR] running=true durante la pausa\n");
        return false;
    }

    uint32_t count_while_paused = g_cb_count_0;

    /* Verifica che il contatore non avanzi mentre il timer � fermo */
    busy_delay(MYTIMER_TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != count_while_paused) {
        printf("  [ERR] count cambiato in pausa: %lu -> %lu\n",
               (unsigned long)count_while_paused, (unsigned long)g_cb_count_0);
        return false;
    }

    /* Riprende con MyTIMER_start (NO RESET) e verifica nuovi tick */
    if (MyTIMER_start(t2) != MYLIB_OK) return false;
    if (!MyTIMER_get_state(t2).running) {
        printf("  [ERR] running=false dopo resume\n");
        MyTIMER_stop(t2);
        return false;
    }

    timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 <= count_while_paused && --timeout > 0) {}

    MyTIMER_stop(t2);
    if (g_cb_count_0 <= count_while_paused) {
        printf("  [ERR] timeout dopo resume: count rimasto a %lu\n",
               (unsigned long)g_cb_count_0);
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 5: Multiple Match Registers (INTERRUPT_0 and MYTIMER_MATCH_1) on MYTIMER_ID_3
 * ========================================================================= */
static bool test_multiple_match_channels(void) {
    MyTIMER_handle_t *t3 = MyTIMER_get_handle(MYTIMER_ID_3);
    if (t3 == NULL) return false;

    g_cb_count_0 = 0;
    g_cb_count_1 = 0;
    g_order_ok = false;

    if (MyTIMER_set_timescale_unit(t3, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FOURTH) != MYLIB_OK) return false;

    /* INTERRUPT_0 a 5ms (solo interrupt), MYTIMER_MATCH_1 a 12ms (interrupt + stop) */
    if (MyTIMER_init_match(t3, MYTIMER_MATCH_0, 5, MYTIMER_GENERATE_INTERRUPT) != MYLIB_OK) return false;
    if (MyTIMER_init_match(t3, MYTIMER_MATCH_1, 12, MYTIMER_GENERATE_INTERRUPT | MYTIMER_STOP_AFTER) != MYLIB_OK) return false;

    if (MyTIMER_set_match_callback(t3, MYTIMER_MATCH_0, cb_counter_0) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t3, MYTIMER_MATCH_1, cb_counter_1) != MYLIB_OK) return false;

    if (MyTIMER_start(t3) != MYLIB_OK) return false;

    uint32_t timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_1 == 0 && --timeout > 0) {}

    bool still_running = MyTIMER_get_state(t3).running;
    MyTIMER_stop(t3);

    if (g_cb_count_0 != 1 || g_cb_count_1 != 1 || !g_order_ok || still_running) {
        printf("  [ERR] multi-match errato: cb0=%lu cb1=%lu order=%d running=%d\n",
               (unsigned long)g_cb_count_0, (unsigned long)g_cb_count_1,
               (int)g_order_ok, (int)still_running);
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 6: MyTIMER_reset & MyTIMER_restart (TCR/TC/PC reset + MCR preserved)
 * ========================================================================= */
static bool test_reset_and_restart(void) {
    MyTIMER_handle_t *t0 = MyTIMER_get_handle(MYTIMER_ID_0);
    if (t0 == NULL) return false;

    g_cb_count_0 = 0;

    if (MyTIMER_set_timescale_unit(t0, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FOURTH) != MYLIB_OK) return false;
    /* Intervallo da 20ms: lascia margine per resettare prima del primo match */
    if (MyTIMER_init_match(t0, MYTIMER_MATCH_0, 20, MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t0, MYTIMER_MATCH_0, cb_counter_0) != MYLIB_OK) return false;

    if (MyTIMER_start(t0) != MYLIB_OK) return false;

    /* Attende che TC avanzi */
    uint32_t timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (LPC_TIM0->TC == 0 && --timeout > 0) {}
    if (timeout == 0) {
        printf("  [ERR] timeout: TC non si e' incrementato dopo start\n");
        MyTIMER_stop(t0);
        return false;
    }

    /* Reset: rilascio bit TCR[1], TC=0, PC=0, timer fermo e MCR preservato */
    if (MyTIMER_reset(t0) != MYLIB_OK) return false;

    MyTIMER_state_t st = MyTIMER_get_state(t0);
    if (st.running || LPC_TIM0->TCR != 0 || LPC_TIM0->TC != 0 || LPC_TIM0->PC != 0) {
        printf("  [ERR] registri errati dopo reset: running=%d TCR=0x%lX TC=%lu PC=%lu\n",
               (int)st.running, (unsigned long)LPC_TIM0->TCR,
               (unsigned long)LPC_TIM0->TC, (unsigned long)LPC_TIM0->PC);
        return false;
    }

    busy_delay(MYTIMER_TEST_TIMEOUT_LOOPS / 10);
    if (g_cb_count_0 != 0 || LPC_TIM0->TC != 0) {
        printf("  [ERR] il timer ha continuato a contare dopo reset: cb=%lu TC=%lu\n",
               (unsigned long)g_cb_count_0, (unsigned long)LPC_TIM0->TC);
        return false;
    }

    /* Restart: deve ripartire da 0 e far scattare il match (MCR preservato) */
    if (MyTIMER_restart(t0) != MYLIB_OK) return false;
    if (!MyTIMER_get_state(t0).running) {
        printf("  [ERR] running=false dopo MyTIMER_restart\n");
        MyTIMER_stop(t0);
        return false;
    }

    timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 == 0 && --timeout > 0) {}
    MyTIMER_stop(t0);

    if (g_cb_count_0 == 0) {
        printf("  [ERR] timeout dopo restart: nessun interrupt ricevuto\n");
        return false;
    }

    return true;
}

/* =========================================================================
 * Test 7: MyTIMER_set_timescale_raw (PCLKSEL, PR, MCR reset & match)
 * ========================================================================= */
static bool test_timescale_raw(void) {
    MyTIMER_handle_t *t1 = MyTIMER_get_handle(MYTIMER_ID_1);
    if (t1 == NULL) return false;

    g_cb_count_0 = 0;

    /* Imposta prima MYTIMER_DIVIDER_HALF (!= 0) per verificare la pulizia dei bit PCLKSEL0[5:4] */
    if (MyTIMER_set_timescale_raw(t1, 100U, MYTIMER_DIVIDER_HALF) != MYLIB_OK) return false;
    uint32_t sel_half = (LPC_SC->PCLKSEL0 >> 4) & 0x3UL;
    if (sel_half != (uint32_t)MYTIMER_DIVIDER_HALF) {
        printf("  [ERR] PCLKSEL0[5:4] atteso=%u ottenuto=%lu\n",
               (unsigned)MYTIMER_DIVIDER_HALF, (unsigned long)sel_half);
        return false;
    }

    /* Imposta un match, poi cambia timescale: MCR deve tornare a 0 */
    if (MyTIMER_init_match(t1, MYTIMER_MATCH_0, 5, MYTIMER_GENERATE_INTERRUPT | MYTIMER_STOP_AFTER) != MYLIB_OK) return false;

    uint32_t pclk = SystemCoreClock / 4U; // divider = MYTIMER_DIVIDER_FOURTH
    if (pclk < 1000U) {
        printf("  [ERR] pclk troppo basso: %lu\n", (unsigned long)pclk);
        return false;
    }
    uint32_t pr_1ms = (pclk / 1000U) - 1U;

    if (MyTIMER_set_timescale_raw(t1, pr_1ms, MYTIMER_DIVIDER_FOURTH) != MYLIB_OK) return false;

    uint32_t sel_fourth = (LPC_SC->PCLKSEL0 >> 4) & 0x3UL;
    if (sel_fourth != (uint32_t)MYTIMER_DIVIDER_FOURTH || LPC_TIM1->PR != pr_1ms ||
        LPC_TIM1->MCR != 0 || LPC_TIM1->TCR != 0 ||
        LPC_TIM1->TC != 0 || LPC_TIM1->PC != 0) {
        printf("  [ERR] registri errati dopo set_timescale_raw: PCLKSEL=%lu PR=%lu MCR=0x%lX TCR=0x%lX TC=%lu PC=%lu\n",
               (unsigned long)sel_fourth, (unsigned long)LPC_TIM1->PR,
               (unsigned long)LPC_TIM1->MCR, (unsigned long)LPC_TIM1->TCR,
               (unsigned long)LPC_TIM1->TC, (unsigned long)LPC_TIM1->PC);
        return false;
    }

    /* Verifica funzionamento effettivo con prescaler calcolato manualmente (5 ms) */
    if (MyTIMER_init_match(t1, MYTIMER_MATCH_0, 5, MYTIMER_GENERATE_INTERRUPT | MYTIMER_STOP_AFTER) != MYLIB_OK) return false;
    if (MyTIMER_set_match_callback(t1, MYTIMER_MATCH_0, cb_counter_0) != MYLIB_OK) return false;
    if (MyTIMER_start(t1) != MYLIB_OK) return false;

    uint32_t timeout = MYTIMER_TEST_TIMEOUT_LOOPS;
    while (g_cb_count_0 == 0 && --timeout > 0) {}

    bool still_running = MyTIMER_get_state(t1).running;
    if (g_cb_count_0 != 1 || still_running) {
        printf("  [ERR] match raw fallito: cb=%lu running=%d\n",
               (unsigned long)g_cb_count_0, (int)still_running);
        MyTIMER_stop(t1);
        return false;
    }

    return true;
}

/* =========================================================================
 * Entry point to run the full suite
 * ========================================================================= */
void MyTIMER_run_test_suite(void) {
    uint32_t passed = 0;
    uint32_t failed = 0;

    printf("=== Avvio MyTIMER test suite ===\n");
    MYTIMER_RUN_TEST(test_validation);
    MYTIMER_RUN_TEST(test_oneshot);
    MYTIMER_RUN_TEST(test_periodic_and_stop);
    MYTIMER_RUN_TEST(test_pause_and_resume);
    MYTIMER_RUN_TEST(test_multiple_match_channels);
    MYTIMER_RUN_TEST(test_reset_and_restart);
    MYTIMER_RUN_TEST(test_timescale_raw);
    printf("=== Risultato: %lu/%lu superati (%lu falliti) ===\n",
           (unsigned long)passed, (unsigned long)(passed + failed),
           (unsigned long)failed);
}