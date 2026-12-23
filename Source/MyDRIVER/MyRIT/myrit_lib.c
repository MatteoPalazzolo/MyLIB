#if 0
#include <stddef.h>
#include <stdbool.h>
#include "LPC17xx.h"
#include "MyRIT.h"

#define MAX_RIT_CALLBACKS 4
#define TICKS_PER_MS   		25000UL // 25MHz is base freq

typedef struct {
    void_callback_t callback;
    uint32_t period_ticks; // Set on bind ; Ogni quanti tick scattare (es. 1 = ogni tick, 5 = ogni 5 tick)
	uint32_t offset_ticks; // Set on bind 
    uint32_t counter;      // Set each tick ; Contatore interno corrente
} RIT_task_t;

static volatile RIT_task_t rit_tasks[MAX_RIT_CALLBACKS] = { { NULL, 0, 0, 0 } };
static bool is_init = false;

void MyRIT_init_temp(void) {
    if (is_init) return;
		is_init = true;
	
    // Accende l'alimentazione della periferica RIT (bit 16 di PCONP)
    LPC_SC->PCONP |= (1U << 16);

    // Assicura PCLK_RIT = CCLK/4 = 25 MHz (bit [27:26] = 00 in PCLKSEL1)
    LPC_SC->PCLKSEL1 &= ~(0b11U << 26);

    // Imposta il valore di match e azzera maschera e contatore
    LPC_RIT->RICOMPVAL = TICKS_PER_MS - 1UL;
    LPC_RIT->RIMASK    = 0x00000000UL;
    LPC_RIT->RICOUNTER = 0x00000000UL;

    // Configura RICTRL:
    // Bit 0 (RITINT)   = 1 -> pulisce eventuali flag pendenti (W1C)
    // Bit 1 (RITENCLR) = 1 -> azzera RICOUNTER automaticamente al match
    // Bit 2 (RITENBR)  = 1 -> ferma il timer durante i breakpoint in debug
    // Bit 3 (RITEN)    = 0 -> timer inizialmente fermo
    LPC_RIT->RICTRL = (1U << 0) | (1U << 1) | (1U << 2);

    // Abilita interrupt RIT nel NVIC (priorità leggermente più bassa di EINT3)
    NVIC_SetPriority(RIT_IRQn, 2);
    NVIC_EnableIRQ(RIT_IRQn);
}

void MyRIT_deinit(void) {
    if (!is_init) return;

    /* 1. Disabilita l'interrupt sull'NVIC prima di toccare i registri e l'array */
    NVIC_DisableIRQ(RIT_IRQn);

    /* 2. Ferma il timer (RITEN = 0) e pulisce eventuali flag pendenti (RITINT W1C) */
    LPC_RIT->RICTRL = (1UL << 0);
    LPC_RIT->RICOUNTER = 0UL;

    /* 3. Pulisce tutti gli slot dei task registrati */
    for (uint8_t i = 0U; i < MAX_RIT_CALLBACKS; i++) {
        rit_tasks[i].callback     = NULL;
        rit_tasks[i].period_ticks = 0U;
        rit_tasks[i].offset_ticks = 0U;
        rit_tasks[i].counter      = 0U;
    }

    /* 4. Spegne l'alimentazione della periferica RIT in PCONP (bit 16) */
    LPC_SC->PCONP &= ~(1UL << 16);

    /* 5. Permette una futura re-inizializzazione */
    is_init = false;
}

void MyRIT_enable(void) {
		if (!is_init) return;
    LPC_RIT->RICTRL |= (1U << 3);   // Setta RITEN (bit 3)
}

void MyRIT_disable(void) {
		if (!is_init) return;
    LPC_RIT->RICTRL &= ~(1U << 3);  // Azzera RITEN (bit 3)
}

void MyRIT_reset(void) {
		if (!is_init) return;
    uint8_t was_enabled = (LPC_RIT->RICTRL & (1U << 3)) != 0;

    // 1. Ferma momentaneamente il timer per evitare race condition con la ISR
    LPC_RIT->RICTRL &= ~(1U << 3);
    LPC_RIT->RICOUNTER = 0;

    // 2. Riporta tutti i task al loro punto di partenza (incluso l'eventuale offset)
    for (uint8_t i = 0; i < MAX_RIT_CALLBACKS; i++) {
        if (rit_tasks[i].callback != NULL) {
            rit_tasks[i].counter = (rit_tasks[i].offset_ticks == 0)
                                   ? 0 : (rit_tasks[i].period_ticks - rit_tasks[i].offset_ticks);
        }
    }

    // 3. Se era attivo prima del reset, lo riavvia
    if (was_enabled) {
        LPC_RIT->RICTRL |= (1U << 3);
    }
}

MyLIB_err_t MyRIT_bind(void_callback_t callback, uint32_t period_ticks, uint32_t offset_ticks) {
    if (callback == NULL)   return MYLIB_ERR_NULL_PTR;    // ERROR: callback can't be null
    if (period_ticks == 0)  return MYLIB_ERR_INVALID_ARG; // ERROR: period can't be 0
		if (offset_ticks >= period_ticks) return MYLIB_ERR_INVALID_ARG; // ERROR: offset can't be greater than period

		// evita duplicati
    for (uint8_t i = 0; i < MAX_RIT_CALLBACKS; i++) {
        if (rit_tasks[i].callback == callback) {
            return MYLIB_OK;
        }
    }
	
    for (uint8_t i = 0; i < MAX_RIT_CALLBACKS; i++) {
        if (rit_tasks[i].callback == NULL) {
						NVIC_DisableIRQ(RIT_IRQn);
            rit_tasks[i].period_ticks = period_ticks;
            rit_tasks[i].offset_ticks = offset_ticks;
            rit_tasks[i].counter      =(offset_ticks == 0) ? 0 : (period_ticks - offset_ticks);
            rit_tasks[i].callback     = callback;
						if (is_init) {
                NVIC_EnableIRQ(RIT_IRQn);
            }
            return MYLIB_OK; // OK
        }
    }

    return MYLIB_ERR_FULL; // ERROR: slots full
}

MyLIB_err_t MyRIT_unbind(void_callback_t callback) {
    if (callback == NULL) return MYLIB_ERR_NULL_PTR;

    for (uint8_t i = 0U; i < MAX_RIT_CALLBACKS; i++) {
        if (rit_tasks[i].callback == callback) {
            NVIC_DisableIRQ(RIT_IRQn);
            rit_tasks[i].callback     = NULL;
            rit_tasks[i].period_ticks = 0U;
            rit_tasks[i].offset_ticks = 0U;
            rit_tasks[i].counter      = 0U;
            if (is_init) {
                NVIC_EnableIRQ(RIT_IRQn);
            }
            return MYLIB_OK;
        }
    }

    return MYLIB_ERR_NOT_FOUND;
}

void RIT_IRQHandler_temp(void) {
    // Pulisce subito il flag di interrupt (bit 0 = RITINT, Write-1-to-Clear)
    LPC_RIT->RICTRL |= (1U << 0);

    // Aggiorna i contatori virtuali ed esegue i task scaduti
    for (uint8_t i = 0; i < MAX_RIT_CALLBACKS; i++) {
        if (rit_tasks[i].callback != NULL) {
            rit_tasks[i].counter++;
            if (rit_tasks[i].counter >= rit_tasks[i].period_ticks) {
                rit_tasks[i].counter = 0;
                rit_tasks[i].callback();
            }
        }
    }
}
#endif