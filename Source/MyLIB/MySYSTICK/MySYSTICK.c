#include "LPC17xx.h"
#include "MySYSTICK.h"
#include <stddef.h>
#include <stdbool.h>

#define SystemCoreClock 100000000

static volatile MySYSTICK_time_t current_time = 0;
static uint32_t current_timescale = 0;
static bool initialized = false;
static MySYSTICK_handler_t systick_handler = NULL;

void SysTick_Handler(void) {
	current_time++;
	if (systick_handler != NULL) systick_handler();
}

MyLIB_err_t MySYSTICK_init(MySYSTICK_timescale_t timescale) {
	uint32_t ticks = timescale;
	SysTick_Config(ticks);
	current_timescale = ticks;
	current_time = 0;
	initialized = true;
	return MYLIB_OK;
}

MySYSTICK_timescale_t MySYSTICK_get_timescale() {
	return current_timescale;
}

MySYSTICK_time_t MySYSTICK_get_time(MySYSTICK_timescale_t timescale) {	
	if (timescale == 0) {
		return 0;
	}

	uint32_t ticks;
	uint32_t scale;

	__disable_irq();
	ticks = current_time;
	scale = current_timescale;
	__enable_irq();

	uint64_t elapsed_cycles = (uint64_t)ticks * (uint64_t)scale;
	return (MySYSTICK_time_t)(elapsed_cycles / (uint64_t)timescale);
}

MyLIB_err_t MySYSTICK_set_handler(MySYSTICK_handler_t handler) {
	if (handler == NULL) return MYLIB_ERR_INVALID_ARG;
	systick_handler = handler;
	return MYLIB_OK;
}

void MySYSTICK_wait(uint32_t time, MySYSTICK_timescale_t timescale) {
	if (time == 0U || timescale == 0U) {
		return;
	}

	uint32_t start = MySYSTICK_get_time(timescale);
	while ((uint32_t)(MySYSTICK_get_time(timescale) - start) < time) {
		__ASM("nop");
	}
}