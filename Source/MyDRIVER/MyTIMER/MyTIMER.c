#include "MyTIMER.h"
#include <stddef.h>
#include <stdbool.h>
#include "LPC17xx.h"

typedef struct interrupt_ctx {
	volatile uint32_t *interrupt_register; // Registro dell'interrupt (MR0-MR3)
	void_callback_t callback;
} interrupt_ctx_t ;

struct timer_ctx {
	LPC_TIM_TypeDef *timer_register_struct; // Pointer alla struct hardware
	uint32_t pcomp_bitmask; // Power Control bitmask
	IRQn_Type irq_ptr; // Puntatore all'IRQ del timer
	volatile uint32_t *pclk_divider_ptr; // Puntatore al registro del divisore di clock
	uint8_t pclk_divider_bit_pos; // Posizione nel registro del divisore di clock
	interrupt_ctx_t interrupts[MYTIMER_NUM_INTERRUPTS];
	
	bool initialized;
};

static struct timer_ctx timers[] = {
	{
		.timer_register_struct = LPC_TIM0,
		.pcomp_bitmask = (1UL << 1),
		.irq_ptr = TIMER0_IRQn,
		.pclk_divider_ptr = &(LPC_SC->PCLKSEL0),
		.pclk_divider_bit_pos = 2,
		.interrupts = {
			{
				.interrupt_register = &(LPC_TIM0->MR0),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM0->MR1),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM0->MR2),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM0->MR3),
				.callback = NULL
			}
		},
		.initialized = false
	},
	{
		.timer_register_struct = LPC_TIM1,
		.pcomp_bitmask = (1UL << 2),
		.irq_ptr = TIMER1_IRQn,
		.pclk_divider_ptr = &(LPC_SC->PCLKSEL0),
		.pclk_divider_bit_pos = 4,
		.interrupts = {
			{
				.interrupt_register = &(LPC_TIM1->MR0),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM1->MR1),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM1->MR2),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM1->MR3),
				.callback = NULL
			}
		},
		.initialized = false
	},
	{
		.timer_register_struct = LPC_TIM2,
		.pcomp_bitmask = (1UL << 22),
		.irq_ptr = TIMER2_IRQn,
		.pclk_divider_ptr = &(LPC_SC->PCLKSEL1),
		.pclk_divider_bit_pos = 12,
		.interrupts = {
			{
				.interrupt_register = &(LPC_TIM2->MR0),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM2->MR1),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM2->MR2),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM2->MR3),
				.callback = NULL
			}
		},
		.initialized = false
	},
	{
		.timer_register_struct = LPC_TIM3,
		.pcomp_bitmask = (1UL << 23),
		.irq_ptr = TIMER3_IRQn,
		.pclk_divider_ptr = &(LPC_SC->PCLKSEL1),
		.pclk_divider_bit_pos = 14,
		.interrupts = {
			{
				.interrupt_register = &(LPC_TIM3->MR0),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM3->MR1),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM3->MR2),
				.callback = NULL
			},
			{
				.interrupt_register = &(LPC_TIM3->MR3),
				.callback = NULL
			}
		},
		.initialized = false
	}
};

static void _MyTIMER_init(MyTIMER_handle_t *handle) {
	LPC_SC->PCONP |= handle->pcomp_bitmask; // Power up timer
	handle->timer_register_struct->TCR = (1UL << 1); // Reset timer (bit 1 = 1) e stop timer (bit 0 = 0)
	handle->timer_register_struct->CTCR = 0; // Inizializza il timer in timer mode
	handle->timer_register_struct->PR = 0; // Imposta la massima risoluzione possibile (PC incrementato ogni clock)
	// Clear degli interrupt (bit 0-5)
	handle->timer_register_struct->IR = (1UL) | (1UL << 1) | (1UL << 2) | (1UL << 3) | (1UL << 4) | (1UL << 5);
	handle->timer_register_struct->MCR = 0; // Disabilita tutti gli interrupt
	NVIC_EnableIRQ(handle->irq_ptr);
	NVIC_ClearPendingIRQ(handle->irq_ptr); // Rimuove gli IRQ rimanenti
}

static void _MyTIMER_reset(MyTIMER_handle_t *handle) {
	NVIC_DisableIRQ(handle->irq_ptr); // Disabilita gli interrupt
	handle->timer_register_struct->TCR = (1UL << 1); // Reset timer (bit 1 = 1) e stop timer (bit 0 = 0)
	// Clear degli interrupt (bit 0-5)
	handle->timer_register_struct->TCR = 0; // Rilascia il bit di reset
	handle->timer_register_struct->TC = 0;
	handle->timer_register_struct->PC = 0;
	
	handle->timer_register_struct->IR = (1UL) | (1UL << 1) | (1UL << 2) | (1UL << 3) | (1UL << 4) | (1UL << 5);
	handle->timer_register_struct->MCR = 0; // Disabilita tutti gli interrupt
	
	NVIC_ClearPendingIRQ(handle->irq_ptr); // Rimuove gli IRQ rimanenti
	NVIC_EnableIRQ(handle->irq_ptr); // Abilita gli interrupt
}
static void _MyTIMER_reset_no_interrupt(MyTIMER_handle_t *handle) {
	NVIC_DisableIRQ(handle->irq_ptr); // Disabilita gli interrupt
	handle->timer_register_struct->TCR = (1UL << 1); // Reset timer (bit 1 = 1) e stop timer (bit 0 = 0)
	// Clear degli interrupt (bit 0-5)
	handle->timer_register_struct->TCR = 0; // Rilascia il bit di reset
	handle->timer_register_struct->TC = 0;
	handle->timer_register_struct->PC = 0;
	
	handle->timer_register_struct->IR = (1UL) | (1UL << 1) | (1UL << 2) | (1UL << 3) | (1UL << 4) | (1UL << 5);
	
	NVIC_ClearPendingIRQ(handle->irq_ptr); // Rimuove gli IRQ rimanenti
	NVIC_EnableIRQ(handle->irq_ptr); // Abilita gli interrupt
}

static void _MyTIMER_stop(MyTIMER_handle_t *handle) {
	handle->timer_register_struct->TCR = (1UL << 1); // Reset timer (bit 1 = 1) e stop timer (bit 0 = 0)
	// Clear degli interrupt (bit 0-5)
	handle->timer_register_struct->IR = (1UL) | (1UL << 1) | (1UL << 2) | (1UL << 3) | (1UL << 4) | (1UL << 5);
	NVIC_ClearPendingIRQ(handle->irq_ptr); // Rimuove gli IRQ rimanenti
}

MyTIMER_handle_t *MyTIMER_get_handle(MyTIMER_id_t id) {
	if (id >= MYTIMER_NUM_TIMERS || id < 0) return NULL;
	MyTIMER_handle_t *handle = &timers[id];
	if (!handle->initialized) {
		_MyTIMER_init(handle);
		handle->initialized = true;
	}
	return handle;
};

MyLIB_err_t MyTIMER_set_timescale_unit(MyTIMER_handle_t *handle, MyLIB_timescale_t timescale, MyTIMER_divider_t divider) {
	uint32_t clk_div;
    switch (divider) {
        case MYTIMER_DIVIDER_FULL:   clk_div = 1U; break;
        case MYTIMER_DIVIDER_HALF:   clk_div = 2U; break;
        case MYTIMER_DIVIDER_FORTH:  clk_div = 4U; break;
        case MYTIMER_DIVIDER_EIGHTH: clk_div = 8U; break;
        default:     return MYLIB_ERR_INVALID_ARG;
    }
	
	uint32_t pclk = SystemCoreClock / clk_div;
    if (pclk < (uint32_t)timescale) {
        return MYLIB_ERR_INVALID_ARG;
    }
    uint32_t pr_value = (pclk / (uint32_t)timescale) - 1U;
	
	return MyTIMER_set_timescale_raw(handle, pr_value, divider);
}

MyLIB_err_t MyTIMER_set_timescale_raw(MyTIMER_handle_t *handle, uint32_t prescaler, MyTIMER_divider_t divider) {
	uint32_t clk_div;
    switch (divider) {
        case MYTIMER_DIVIDER_FULL:   clk_div = 1U; break;
        case MYTIMER_DIVIDER_HALF:   clk_div = 2U; break;
        case MYTIMER_DIVIDER_FORTH:  clk_div = 4U; break;
        case MYTIMER_DIVIDER_EIGHTH: clk_div = 8U; break;
        default:     return MYLIB_ERR_INVALID_ARG;
    }
	
    _MyTIMER_reset(handle);
	
	uint32_t shift = handle->pclk_divider_bit_pos;
    uint32_t reg   = *handle->pclk_divider_ptr;
    reg &= ~(3UL << shift);
    reg |=  ((uint32_t)divider << shift);
    *handle->pclk_divider_ptr = reg;
	
	handle->timer_register_struct->PR = prescaler;
	return MYLIB_OK;
}

MyLIB_err_t MyTIMER_init_match(
	MyTIMER_handle_t *handle,
	MyTIMER_match_id_t match_id,
	uint32_t interval,
	uint8_t interrupt_flags
) {
	if (match_id < 0 || match_id >= MYTIMER_NUM_INTERRUPTS) return MYLIB_ERR_INVALID_ARG;
	
	if (interrupt_flags > 0x7U) { // 0b111
		return MYLIB_ERR_INVALID_ARG;
	}
	uint8_t mask_pos = match_id * 3;
	if (mask_pos >= 12 || mask_pos % 3 != 0) {
		return MYLIB_ERR_INVALID_ARG;
	}
	
	_MyTIMER_reset_no_interrupt(handle);
	
	uint32_t mask = (uint32_t)0b111 << mask_pos;
	handle->timer_register_struct->MCR = (handle->timer_register_struct->MCR & ~mask) |
	                          ((uint32_t)(interrupt_flags & 0x7u) << mask_pos);
	
	*handle->interrupts[match_id].interrupt_register = interval;
	
	return MYLIB_OK;
}

MyLIB_err_t MyTIMER_set_match_callback(MyTIMER_handle_t *handle, MyTIMER_match_id_t match_id, void_callback_t callback) {
	if (match_id < 0 || match_id >= MYTIMER_NUM_INTERRUPTS) return MYLIB_ERR_INVALID_ARG;
	handle->interrupts[match_id].callback = callback;
	return MYLIB_OK;
}

MyLIB_err_t MyTIMER_start(MyTIMER_handle_t *handle) {
	handle->timer_register_struct->TCR = (1 << 0); // Timer start (bit 0 = 1)
	return MYLIB_OK;
}
MyLIB_err_t MyTIMER_stop(MyTIMER_handle_t *handle) {
	handle->timer_register_struct->TCR = 0; // Timer pause (bit 0 = 0)
	return MYLIB_OK;
}
MyLIB_err_t MyTIMER_reset(MyTIMER_handle_t *handle) {
	_MyTIMER_reset_no_interrupt(handle);
	return MYLIB_OK;
}
MyLIB_err_t MyTIMER_restart(MyTIMER_handle_t *handle) {
	_MyTIMER_reset_no_interrupt(handle);
	handle->timer_register_struct->TCR = (1 << 0); // Timer start (bit 0 = 1)
	return MYLIB_OK;
}

void MyTIMER_handle_interrupt(MyTIMER_handle_t *handle) {
	int i;
	for (i = 0; i < MYTIMER_NUM_INTERRUPTS; i++) {
		uint32_t mask = (1UL << i);
		if (handle->timer_register_struct->IR & mask) {
			handle->timer_register_struct->IR = mask; // Clear del singolo interrupt (write-1-to-clear)
			if (handle->interrupts[i].callback != NULL) {
				handle->interrupts[i].callback();
			}
		}
	}
}

MyTIMER_state_t MyTIMER_get_state(MyTIMER_handle_t *handle) {
	return (MyTIMER_state_t){
		.initialized = handle->initialized,
		.running = (handle->timer_register_struct->TCR) & 1
	};
}

void TIMER0_IRQHandler(void) { MyTIMER_handle_interrupt(&(timers[MYTIMER_ID_0])); }
void TIMER1_IRQHandler(void) { MyTIMER_handle_interrupt(&(timers[MYTIMER_ID_1])); }
void TIMER2_IRQHandler(void) { MyTIMER_handle_interrupt(&(timers[MYTIMER_ID_2])); }
void TIMER3_IRQHandler(void) { MyTIMER_handle_interrupt(&(timers[MYTIMER_ID_3])); }