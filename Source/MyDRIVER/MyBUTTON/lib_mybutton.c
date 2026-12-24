#if 0
#include <stddef.h>
#include <stdbool.h>
#include "LPC17xx.h"
#include "MyBUTTON.h"
#include "MyRIT.h"

#define PIN_INT0                (1UL << 10)
#define PIN_KEY1                (1UL << 11)
#define PIN_KEY2                (1UL << 12)
#define MAX_CALLBACKS_PER_EVENT 4U

#define DEBOUNCE_POLL_MS        10U
#define DEBOUNCE_TICKS          5U  // 5 * 10 ms = 50 ms 

typedef struct {
    uint32_t pin_mask;
    uint8_t  is_pressed;
    uint8_t  use_debounce;   /* 1 = filtrato via RIT, 0 = immediato in EINT3 */
    uint8_t  debounce_ticks;
    MyBUTTON_callback_t on_press[MAX_CALLBACKS_PER_EVENT];
    MyBUTTON_callback_t on_release[MAX_CALLBACKS_PER_EVENT];
} BUTTON_state_t;

static volatile BUTTON_state_t buttons[MYBUTTON_NUM_IDS] = {
    { PIN_INT0, 0U, 0U, 0U, {NULL}, {NULL} }, /* P2.10 -> INT0 */
    { PIN_KEY1, 0U, 0U, 0U, {NULL}, {NULL} }, /* P2.11 -> KEY1 */
    { PIN_KEY2, 0U, 0U, 0U, {NULL}, {NULL} }  /* P2.12 -> KEY2 */
};

static void invoke_callbacks(volatile MyBUTTON_callback_t *cb_list) {
    for (uint8_t j = 0U; j < MAX_CALLBACKS_PER_EVENT; j++) {
        if (cb_list[j] != NULL) {
            cb_list[j]();
        }
    }
}

static void button_debounce_task(void) {
    for (uint8_t i = 0U; i < MYBUTTON_NUM_IDS; i++) {
        if (buttons[i].use_debounce && buttons[i].debounce_ticks > 0U) {
            buttons[i].debounce_ticks--;

            if (buttons[i].debounce_ticks == 0U) {
                uint32_t mask = buttons[i].pin_mask;
                uint8_t phys_pressed = ((LPC_GPIO2->FIOPIN & mask) == 0U) ? 1U : 0U;

                if (phys_pressed && !buttons[i].is_pressed) {
                    buttons[i].is_pressed = 1U;
                    invoke_callbacks(buttons[i].on_press);
                } else if (!phys_pressed && buttons[i].is_pressed) {
                    buttons[i].is_pressed = 0U;
                    invoke_callbacks(buttons[i].on_release);
                }

                LPC_GPIOINT->IO2IntClr  = mask;
                LPC_GPIOINT->IO2IntEnF |= mask;
                LPC_GPIOINT->IO2IntEnR |= mask;
            }
        }
    }
}

MyLIB_err_t MyBUTTON_init(uint8_t button_flags, uint8_t debounce_flags) {
    if (button_flags == 0U || (button_flags & (uint8_t)~MYBUTTON_ALL)) {
        return MYLIB_ERR_INVALID_ARG;
    }
    if (debounce_flags & (uint8_t)~button_flags) {
        return MYLIB_ERR_INVALID_ARG; /* Debounce richiesto su un tasto non inizializzato */
    }

    uint32_t gpio2_mask = 0UL;

    if (button_flags & MYBUTTON_INT0) {
        LPC_PINCON->PINSEL4 &= ~(0x03UL << 20);
        gpio2_mask |= PIN_INT0;
        buttons[0].use_debounce = (debounce_flags & MYBUTTON_INT0) ? 1U : 0U;
    }

    if (button_flags & MYBUTTON_KEY1) {
        LPC_PINCON->PINSEL4 &= ~(0x03UL << 22);
        gpio2_mask |= PIN_KEY1;
        buttons[1].use_debounce = (debounce_flags & MYBUTTON_KEY1) ? 1U : 0U;
    }

    if (button_flags & MYBUTTON_KEY2) {
        LPC_PINCON->PINSEL4 &= ~(0x03UL << 24);
        gpio2_mask |= PIN_KEY2;
        buttons[2].use_debounce = (debounce_flags & MYBUTTON_KEY2) ? 1U : 0U;
    }

    /* Aggancia il RIT solo se almeno un pulsante richiede il debouncing */
    if (debounce_flags != 0U) {
        MyRIT_init();
        MyLIB_err_t err = MyRIT_bind(button_debounce_task, DEBOUNCE_POLL_MS, 0U);
        if (err != MYLIB_OK) {
            return err;
        }
        MyRIT_enable();
    }

    LPC_GPIO2->FIODIR      &= ~gpio2_mask;
    LPC_GPIOINT->IO2IntClr  = gpio2_mask;
    LPC_GPIOINT->IO2IntEnF |= gpio2_mask;
    LPC_GPIOINT->IO2IntEnR |= gpio2_mask;

    NVIC_SetPriority(EINT3_IRQn, 1);
    NVIC_EnableIRQ(EINT3_IRQn);

    return MYLIB_OK;
}

MyLIB_err_t MyBUTTON_bind(MyBUTTON_ids_t button_flags, MyBUTTON_events_t event_flags, MyBUTTON_callback_t callback) {
    if (callback == NULL) return MYLIB_ERR_NULL_PTR;
    if (button_flags == 0 || (button_flags & (uint8_t)~MYBUTTON_ALL)) return MYLIB_ERR_INVALID_ARG;
    if (event_flags == 0 || (event_flags & (uint8_t)~MYBUTTON_ONALL)) return MYLIB_ERR_INVALID_ARG;

    for (uint8_t b = 0U; b < MYBUTTON_NUM_IDS; b++) {
        if (button_flags & (1U << b)) {
            for (uint8_t e = 0U; e < MYBUTTON_NUM_EVENTS; e++) {
                if (event_flags & (1U << e)) {
                    volatile MyBUTTON_callback_t *ptr = (e == 0U) ? buttons[b].on_press : buttons[b].on_release;
                    uint8_t i = 0U;
                    while (i < MAX_CALLBACKS_PER_EVENT && ptr[i] != NULL) i++;
                    if (i == MAX_CALLBACKS_PER_EVENT) return MYLIB_ERR_FULL;
                    ptr[i] = callback;
                }
            }
        }
    }

    return MYLIB_OK;
}

void EINT3_IRQHandler(void) {
    const uint32_t falling = LPC_GPIOINT->IO2IntStatF;
    const uint32_t rising  = LPC_GPIOINT->IO2IntStatR;
    const uint32_t pending = falling | rising;

    for (uint8_t i = 0U; i < MYBUTTON_NUM_IDS; i++) {
        uint32_t mask = buttons[i].pin_mask;

        if (pending & mask) {
            if (buttons[i].use_debounce) {
                /* Percorso con debounce: maschera IRQ e delega al RIT */
                LPC_GPIOINT->IO2IntEnF &= ~mask;
                LPC_GPIOINT->IO2IntEnR &= ~mask;
                LPC_GPIOINT->IO2IntClr  = mask;
                buttons[i].debounce_ticks = DEBOUNCE_TICKS;
            } else {
                /* Percorso diretto senza debounce: reazione immediata */
                if (falling & mask) {
                    LPC_GPIOINT->IO2IntClr = mask;
                    if (!buttons[i].is_pressed) {
                        buttons[i].is_pressed = 1U;
                        invoke_callbacks(buttons[i].on_press);
                    }
                }
                if (rising & mask) {
                    LPC_GPIOINT->IO2IntClr = mask;
                    if (buttons[i].is_pressed) {
                        buttons[i].is_pressed = 0U;
                        invoke_callbacks(buttons[i].on_release);
                    }
                }
            }
        }
    }
}
#endif
