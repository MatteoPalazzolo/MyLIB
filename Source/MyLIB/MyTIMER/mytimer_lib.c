#include <stddef.h>
#include "MyTIMER.h"

#define TIMER_COUNT 4U
#define MR_COUNT    4U

/* Puntatori ai registri hardware dei 4 Timer */
static LPC_TIM_TypeDef * const TIMERS[TIMER_COUNT] = {
    LPC_TIM0, LPC_TIM1, LPC_TIM2, LPC_TIM3
};

/* Bit di accensione in LPC_SC->PCONP (User Manual UM10360, Tab. 46) */
static const uint32_t PCONP_BITS[TIMER_COUNT] = {
    (1UL << 1),  /* PCTIM0 */
    (1UL << 2),  /* PCTIM1 */
    (1UL << 22), /* PCTIM2 */
    (1UL << 23)  /* PCTIM3 */
};

/* Numeri IRQ nell'NVIC */
static const IRQn_Type TIMER_IRQS[TIMER_COUNT] = {
    TIMER0_IRQn, TIMER1_IRQn, TIMER2_IRQn, TIMER3_IRQn
};

/* Tabella interna delle callback: [timer 0..3][MR 0..3] */
static MyTIMER_callback_t callbacks[TIMER_COUNT][MR_COUNT] = { { NULL } };

/* Helper: converte la bitmask singolo-bit MyTIMER_ids_t in indice 0..3 (-1 se invalido) */
static int8_t id_to_index(MyTIMER_ids_t id) {
    switch (id) {
        case MyTIMER_T0: return 0;
        case MyTIMER_T1: return 1;
        case MyTIMER_T2: return 2;
        case MyTIMER_T3: return 3;
        default:         return -1;
    }
}

/* Helper: imposta i 2 bit di PCLKSEL0 (T0, T1) o PCLKSEL1 (T2, T3) */
static void set_pclk_divider(uint8_t idx, MyTIMER_divider_t divider) {
    uint32_t div_bits = (uint32_t)divider & 0x03UL;

    if (idx == 0U) {
        LPC_SC->PCLKSEL0 = (LPC_SC->PCLKSEL0 & ~(0x03UL << 2)) | (div_bits << 2);
    } else if (idx == 1U) {
        LPC_SC->PCLKSEL0 = (LPC_SC->PCLKSEL0 & ~(0x03UL << 4)) | (div_bits << 4);
    } else if (idx == 2U) {
        LPC_SC->PCLKSEL1 = (LPC_SC->PCLKSEL1 & ~(0x03UL << 12)) | (div_bits << 12);
    } else if (idx == 3U) {
        LPC_SC->PCLKSEL1 = (LPC_SC->PCLKSEL1 & ~(0x03UL << 14)) | (div_bits << 14);
    }
}

void MyTIMER_init(uint8_t timer_flags) {
    for (uint8_t i = 0U; i < TIMER_COUNT; i++) {
        if (timer_flags & (1U << i)) {
            NVIC_DisableIRQ(TIMER_IRQS[i]);
            LPC_SC->PCONP |= PCONP_BITS[i];      /* Accende il power del timer */
            TIMERS[i]->TCR  = 0x00U;             /* Ferma il timer */
            TIMERS[i]->CTCR = 0x00U;             /* Modalità Timer (incrementa su PCLK) */
            TIMERS[i]->MCR  = 0x0000U;           /* Nessuna azione sui match */
            TIMERS[i]->TC   = 0U;                /* Azzera Timer Counter */
            TIMERS[i]->PC   = 0U;                /* Azzera Prescale Counter */
            TIMERS[i]->IR   = 0x3FU;             /* Pulisce eventuali interrupt pendenti */
            NVIC_ClearPendingIRQ(TIMER_IRQS[i]); /* Pulisce eventuali IRQ pendenti in NVIC */

            for (uint8_t mr = 0U; mr < MR_COUNT; mr++) {
                callbacks[i][mr] = NULL;
            }
        }
    }
}

void MyTIMER_deinit(uint8_t timer_flags) {
    for (uint8_t i = 0U; i < TIMER_COUNT; i++) {
        if (timer_flags & (1U << i)) {
            NVIC_DisableIRQ(TIMER_IRQS[i]);
            TIMERS[i]->TCR  = 0x00U;             /* Ferma il timer */
            TIMERS[i]->MCR  = 0x0000U;           /* Disabilita azioni match */
            TIMERS[i]->TC   = 0U;                /* Azzera TC */
            TIMERS[i]->PC   = 0U;                /* Azzera PC */
            TIMERS[i]->IR   = 0x3FU;             /* Pulisce flag */
            NVIC_ClearPendingIRQ(TIMER_IRQS[i]); /* Pulisce pending in NVIC */
            LPC_SC->PCONP &= ~PCONP_BITS[i];     /* Spegne il power del blocco */

            for (uint8_t mr = 0U; mr < MR_COUNT; mr++) {
                callbacks[i][mr] = NULL;
            }
        }
    }
}

void MyTIMER_start(uint8_t timer_flags) {
    for (uint8_t i = 0U; i < TIMER_COUNT; i++) {
        if (timer_flags & (1U << i)) {
            /* Se era fermo, scarta eventuali flag residui prima di avviare */
            if ((TIMERS[i]->TCR & 0x01U) == 0U) {
                TIMERS[i]->IR = 0x3FU;
                NVIC_ClearPendingIRQ(TIMER_IRQS[i]);
                TIMERS[i]->TCR = 0x01U;          /* Counter Enable = 1, Reset = 0 */
            }
        }
    }
}

void MyTIMER_stop(uint8_t timer_flags) {
    for (uint8_t i = 0U; i < TIMER_COUNT; i++) {
        if (timer_flags & (1U << i)) {
            TIMERS[i]->TCR = 0x00U;              /* Ferma subito il conteggio */
            TIMERS[i]->IR  = 0x3FU;              /* Annulla match scattati un istante prima */
            NVIC_ClearPendingIRQ(TIMER_IRQS[i]); /* Impedisce all'ISR di partire dopo lo stop */
        }
    }
}

void MyTIMER_reset(uint8_t timer_flags) {
    for (uint8_t i = 0U; i < TIMER_COUNT; i++) {
        if (timer_flags & (1U << i)) {
            uint32_t was_running = TIMERS[i]->TCR & 0x01U;

            TIMERS[i]->TCR = 0x00U;              /* Pausa atomica senza impulso CRST (0x02) */
            TIMERS[i]->TC  = 0U;                 /* Azzera direttamente TC */
            TIMERS[i]->PC  = 0U;                 /* Azzera direttamente PC */
            TIMERS[i]->IR  = 0x3FU;              /* Scarta match pendenti pre-reset */
            NVIC_ClearPendingIRQ(TIMER_IRQS[i]); /* Pulisce pending in NVIC */
            TIMERS[i]->TCR = was_running;        /* Ripristina lo stato (fermo o attivo) */
        }
    }
}

void MyTIMER_set_timers(uint8_t timer_flags, MyTIMER_divider_t divider, uint32_t prescaler) {
    for (uint8_t i = 0U; i < TIMER_COUNT; i++) {
        if (timer_flags & (1U << i)) {
            set_pclk_divider(i, divider);
            TIMERS[i]->PR = prescaler;
        }
    }
}

void MyTIMER_set_timers_by_resolution(uint8_t timer_flags, uint32_t resolution_us) {
    if (resolution_us == 0U) return;

    /* PCLK = SystemCoreClock / 4; moltiplichiamo prima di dividere per evitare troncamenti */
    uint64_t total_pclk_ticks = ((uint64_t)MYTIMER_CORE_CLOCK_HZ * (uint64_t)resolution_us) / 4000000ULL;

    /* Protezione contro clock bassissimi (es. 32 kHz) dove resolution_us < 1 tick di PCLK */
    uint32_t prescaler = (total_pclk_ticks > 0ULL) ? (uint32_t)(total_pclk_ticks - 1ULL) : 0UL;

    MyTIMER_set_timers(timer_flags, MyTIMER_DIV_4, prescaler);
}

MyLIB_err_t MyTIMER_set_match(
    MyTIMER_ids_t       timer_id,
    MyTIMER_match_reg_t match_id,
    uint32_t            match_ticks,
    uint8_t             match_mode_flags,
    MyTIMER_callback_t  callback
) {
    /* 1. Validazione timer_id (singolo bit) e match_id (0..3) */
    int8_t idx = id_to_index(timer_id);
    if (idx < 0 || match_id >= MR_COUNT) {
        return MYLIB_ERR_INVALID_ARG;
    }

    /* 2. Validazione flag MCR (non devono esserci bit oltre i 3 previsti: 0x07) */
    if ((match_mode_flags & ~0x07U) != 0U) {
        return MYLIB_ERR_INVALID_ARG;
    }

    /* 3. Con match_ticks == 0 qualunque azione scatterebbe istantaneamente a t = 0 */
    if (match_ticks == 0U && match_mode_flags != 0U) {
        return MYLIB_ERR_INVALID_ARG;
    }

    bool wants_irq = (match_mode_flags & MyTIMER_MODE_INT) != 0U;

    /* 4. Controllo coerenza tra flag INT e puntatore callback */
    if (wants_irq && callback == NULL) {
        return MYLIB_ERR_NULL_PTR;
    }

    /* 5. Protezione contro sovrascrittura accidentale di uno slot già occupato */
    if (wants_irq && callbacks[idx][match_id] != NULL) {
        return MYLIB_ERR_FULL;
    }

    LPC_TIM_TypeDef *tim = TIMERS[idx];
    uint8_t mr = (uint8_t)match_id;

    /* 6. Scrittura del Match Register hardware */
    switch (match_id) {
        case MyTIMER_MR0: tim->MR0 = match_ticks; break;
        case MyTIMER_MR1: tim->MR1 = match_ticks; break;
        case MyTIMER_MR2: tim->MR2 = match_ticks; break;
        case MyTIMER_MR3: tim->MR3 = match_ticks; break;
    }

    /* 7. Aggiornamento dei 3 bit di MCR e pulizia eventuale flag spurio sul singolo MR */
    uint32_t shift = (uint32_t)mr * 3U;
    tim->MCR = (tim->MCR & ~(0x07UL << shift)) | ((uint32_t)match_mode_flags << shift);
    tim->IR  = (1UL << mr);

    /* 8. Gestione callback e NVIC */
    if (wants_irq) {
        callbacks[idx][mr] = callback;
        NVIC_EnableIRQ(TIMER_IRQS[idx]);
    } else {
        /* Se l'interrupt non è richiesto, libera eventuale vecchia callback e aggiorna NVIC */
        callbacks[idx][mr] = NULL;
        if ((tim->MCR & 0x0249UL) == 0UL) {
            NVIC_DisableIRQ(TIMER_IRQS[idx]);
        }
    }

    return MYLIB_OK;
}

/* Handler comune per tutti e 4 i Timer */
static void handle_timer_irq(uint8_t idx) {
    LPC_TIM_TypeDef *tim = TIMERS[idx];
    uint32_t ir = tim->IR;

    for (uint8_t mr = 0U; mr < MR_COUNT; mr++) {
        uint32_t flag = (1UL << mr);
        /* Ricontrolla tim->IR nel caso una callback precedente abbia chiamato stop/reset */
        if ((ir & flag) && (tim->IR & flag)) {
            tim->IR = flag; /* Pulisce il flag hardware PRIMA della callback */
            if (callbacks[idx][mr] != NULL) {
                callbacks[idx][mr]();
            }
        }
    }
}

void TIMER0_IRQHandler(void) { handle_timer_irq(0U); }
void TIMER1_IRQHandler(void) { handle_timer_irq(1U); }
void TIMER2_IRQHandler(void) { handle_timer_irq(2U); }
void TIMER3_IRQHandler(void) { handle_timer_irq(3U); }