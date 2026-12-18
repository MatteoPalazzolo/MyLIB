#include <stdbool.h>
#include <stddef.h>
#include "LPC17xx.h"
#include "MyCOMMON.h"
#include "MyRIT.h"

#define RIT_INT_MASK     (1U << 0)  // interrupt
#define RIT_ENCLR_MASK   (1U << 1)  // enable auto-restart on interrupt
#define RIT_ENBR_MASK    (1U << 2)  // enable for freezing in debug 
#define RIT_EN_MASK      (1U << 3)  // is active
#define PCRIT			 (1U << 16) // for PCONP

void MyRIT_init() {
	LPC_SC->PCONP |= PCRIT; 			// alimentazione
	LPC_SC->PCLKSEL1 &= ~(3U << 26); // 0b00: frequenza a 25MHz

	LPC_RIT->RICTRL |= RIT_ENCLR_MASK | RIT_ENBR_MASK;
	LPC_RIT->RICTRL &= ~RIT_EN_MASK;
	
	LPC_RIT->RICOUNTER = 0U;
	LPC_RIT->RICOMPVAL = 0xFFFFFFFFUL;
	LPC_RIT->RIMASK    = 0U;

	NVIC_SetPriority(RIT_IRQn, 0);
    NVIC_EnableIRQ(RIT_IRQn);

}

void MyRIT_start() {
	LPC_RIT->RICTRL |=  RIT_EN_MASK;   // set bit
}

void MyRIT_stop() {
	LPC_RIT->RICTRL &= ~RIT_EN_MASK;   // clear bit
}

uint32_t MyRIT_get_counter() {
	return LPC_RIT->RICOUNTER;
}

static void rit_apply_match(uint32_t compare_val, uint32_t mask_val, bool reset_counter) {
    NVIC_DisableIRQ(RIT_IRQn);
    bool was_enabled = LPC_RIT->RICTRL & RIT_EN_MASK;

    MyRIT_stop();
    LPC_RIT->RIMASK    = mask_val;
    LPC_RIT->RICOMPVAL = (compare_val == 0U) ? 0U : (compare_val - 1U);

    if (reset_counter) {
        LPC_RIT->RICOUNTER = 0U;
    }
    LPC_RIT->RICTRL |= RIT_INT_MASK; // W1C: scarta eventuale match durante la modifica

    NVIC_ClearPendingIRQ(RIT_IRQn);
    NVIC_EnableIRQ(RIT_IRQn);

    if (was_enabled) {
        MyRIT_start();
    }
}

void MyRIT_set_match_safe(uint32_t compare_val, uint32_t mask_val) {
    rit_apply_match(compare_val, mask_val, true);
}

void MyRIT_set_compare_safe(uint32_t compare_val) {
    rit_apply_match(compare_val, LPC_RIT->RIMASK, false);
}

void MyRIT_set_mask_safe(uint32_t mask_val) {
    rit_apply_match(LPC_RIT->RICOMPVAL + 1U, mask_val, false);
}


static volatile void_callback_t rit_callback = NULL;
void MyRIT_set_callback(void_callback_t callback) {
    NVIC_DisableIRQ(RIT_IRQn);
	rit_callback = callback;
	NVIC_EnableIRQ(RIT_IRQn);
}

void RIT_IRQHandler(void) {
	LPC_RIT->RICTRL |= RIT_INT_MASK;    // W1C
	if (rit_callback) rit_callback();
}
