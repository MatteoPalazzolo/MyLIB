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

#define PCLK_RIT_SHIFT  26U
#define PCLK_RIT_MASK   (3U << PCLK_RIT_SHIFT)

static bool initialized = false;
void MyRIT_init(MyRIT_clock_divider_t clock_divider) {
	if (initialized) return;
	
	LPC_SC->PCONP |= PCRIT; 		    // alimentazione
	
	// clock divider
    uint32_t reg = LPC_SC->PCLKSEL1 & ~PCLK_RIT_MASK;
    LPC_SC->PCLKSEL1 = reg | (((uint32_t)clock_divider & 3U) << PCLK_RIT_SHIFT);

	LPC_RIT->RICTRL = RIT_INT_MASK | RIT_ENCLR_MASK; //  | RIT_ENBR_MASK;
	// LPC_RIT->RICTRL &= ~RIT_EN_MASK; // ^ scrittura a 0 implicita nell'assegnazione sopra
	
	LPC_RIT->RICOUNTER = 0U;
	LPC_RIT->RICOMPVAL = 0xFFFFFFFFUL;
	LPC_RIT->RIMASK    = 0U;

	NVIC_SetPriority(RIT_IRQn, 0);
    NVIC_EnableIRQ(RIT_IRQn);

	initialized = true;
}

void MyRIT_start(void) {
	LPC_RIT->RICTRL |=  RIT_EN_MASK;   // set bit
}

void MyRIT_stop(void) {
	LPC_RIT->RICTRL &= ~RIT_EN_MASK;   // clear bit
}

static void MyRIT_set_counter(uint32_t val) {
	LPC_RIT->RICOUNTER = val;
}

void MyRIT_reset(void) {
	MyRIT_set_counter(0);
}

bool MyRIT_is_running(void) {
	return LPC_RIT->RICTRL & RIT_EN_MASK;
}

uint32_t MyRIT_get_counter(void) {
	return LPC_RIT->RICOUNTER;
}

static inline bool rit_lock(void) {
    NVIC_DisableIRQ(RIT_IRQn);
    bool was_enabled = MyRIT_is_running();
    MyRIT_stop();
    return was_enabled;
}

static inline void rit_unlock(bool was_enabled) {
    LPC_RIT->RICTRL |= RIT_INT_MASK; // discard pending interrupt if any
    NVIC_ClearPendingIRQ(RIT_IRQn);
    NVIC_EnableIRQ(RIT_IRQn);
    if (was_enabled) {
        MyRIT_start();
    }
}

void MyRIT_set_match_safe(uint32_t compare_val, uint32_t mask_val) {
    bool was_en = rit_lock();
    LPC_RIT->RIMASK    = mask_val;
    LPC_RIT->RICOMPVAL = (compare_val == 0U) ? 0U : (compare_val - 1U);
    LPC_RIT->RICOUNTER = 0U;
    rit_unlock(was_en);
}

void MyRIT_set_compare_safe(uint32_t compare_val) {
    bool was_en = rit_lock();
    LPC_RIT->RICOMPVAL = (compare_val == 0U) ? 0U : (compare_val - 1U);
    rit_unlock(was_en);
}

void MyRIT_set_mask_safe(uint32_t mask_val) {
    bool was_en = rit_lock();
    LPC_RIT->RIMASK = mask_val;
    rit_unlock(was_en);
}


/* callback */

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
