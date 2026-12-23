#include "LPC17xx.h"
#include "MySYSTICK.h"
#include <stdbool.h>

#define MINIMUM_PRESCALER_VALUE (SystemCoreClock / (uint32_t)MYLIB_MILLISECONDS)
#define DEFAULT_PRESCALER (SystemCoreClock / (uint32_t)MYLIB_MILLISECONDS)
#define MAXIMUM_PRESCALER_VALUE (1UL << 24)

struct systick_ctx {
	bool initialized;
	uint32_t prescaler;
	void_callback_t handler_callback;
	
	volatile uint32_t ticks;
};

static struct systick_ctx systick = {
	.initialized = false,
	.prescaler = DEFAULT_PRESCALER,
	.handler_callback = NULL,
	.ticks = 0UL
};

void SysTick_Handler(void) {
	if (!systick.initialized) return;
	systick.ticks++;
	if (systick.handler_callback != NULL) systick.handler_callback();
}

static void _MySYSTICK_init(void) {
	SysTick_Config(systick.prescaler);
	systick.ticks = 0UL;
	systick.initialized = true;
}
static uint32_t _MySYSTICK_get_scaled_ticks(MyLIB_timescale_t timescale) {
	uint64_t scaled = ((uint64_t)systick.ticks * (uint64_t)systick.prescaler * (uint64_t)timescale) / (uint64_t)SystemCoreClock;
	return (uint32_t)scaled;
}

MySYSTICK_handle_t *MySYSTICK_get_handle(void) {
	if (!systick.initialized) {
		_MySYSTICK_init();
	}
	return &systick;
}

MyLIB_err_t MySYSTICK_set_timescale_unit(MySYSTICK_handle_t *handle, MyLIB_timescale_t timescale) {
	uint32_t prescaler = (uint32_t)SystemCoreClock / (uint32_t)timescale;
	return MySYSTICK_set_timescale_raw(handle, prescaler);
}
MyLIB_err_t MySYSTICK_set_timescale_raw(MySYSTICK_handle_t *handle, uint32_t prescaler) {
	if (prescaler > MAXIMUM_PRESCALER_VALUE) handle->prescaler = MAXIMUM_PRESCALER_VALUE;
	else if (prescaler < MINIMUM_PRESCALER_VALUE) handle->prescaler = MINIMUM_PRESCALER_VALUE;
	else handle->prescaler = prescaler;
	handle->ticks = 0UL;
	handle->initialized = false;
	return MYLIB_OK;
}
MyLIB_err_t MySYSTICK_set_callback(MySYSTICK_handle_t *handle, void_callback_t callback) {
	handle->handler_callback = callback;
	return MYLIB_OK;
}

MyLIB_err_t MySYSTICK_wait(MySYSTICK_handle_t *handle, uint32_t interval, MyLIB_timescale_t timescale) {
	if (!handle->initialized) return MYLIB_ERR_NOT_INITIALIZED;
	uint32_t scaled_ticks = _MySYSTICK_get_scaled_ticks(timescale) + interval;
	uint32_t current_ticks = _MySYSTICK_get_scaled_ticks(timescale);
	while (scaled_ticks > current_ticks) {
		__ASM("nop");
		current_ticks = _MySYSTICK_get_scaled_ticks(timescale);
	}
	return MYLIB_OK;
}

uint32_t MySYSTICK_get_time(MySYSTICK_handle_t *handle, MyLIB_timescale_t timescale) {
	if (!handle->initialized) return 0;
	return _MySYSTICK_get_scaled_ticks(timescale);
}