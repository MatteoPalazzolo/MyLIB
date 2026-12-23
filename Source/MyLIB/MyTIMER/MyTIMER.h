#pragma once
#include "LPC17xx.h"
#include "MyCOMMON.h"
#include <stdbool.h>

#define MYTIMER_NUM_TIMERS 4
#define MYTIMER_NUM_INTERRUPTS 4

typedef enum {
	TIMER_0 = 0,
	TIMER_1 = 1,
	TIMER_2 = 2,
	TIMER_3 = 3
} MyTIMER_id_t;

typedef enum {
	INTERRUPT_0 = 0,
	INTERRUPT_1 = 1,
	INTERRUPT_2 = 2,
	INTERRUPT_3 = 3
} MyTIMER_match_id_t;

typedef enum {
	GENERATE_INTERRUPT = (1 << 0),
	RESET_AFTER = (1 << 1),
	STOP_AFTER = (1 << 2)
} MyTIMER_interrupt_flag_t;

typedef enum {
	FULL = 1,
	HALF = 2,
	FORTH = 0,
	EIGHTH = 3
} MyTIMER_divider_t; 

/* timer handle */
typedef struct timer_ctx MyTIMER_handle_t;

typedef struct {
	bool initialized;
	bool running;
} MyTIMER_state_t;

/* Recupero dell'handle + inizializzazione */
MyTIMER_handle_t *MyTIMER_get_handle(MyTIMER_id_t id);

/* Imposta la timescale a cui opera il timer */
MyLIB_err_t MyTIMER_set_timescale_unit(MyTIMER_handle_t *handle, MyLIB_timescale_t timescale, MyTIMER_divider_t divider);
MyLIB_err_t MyTIMER_set_timescale_raw(MyTIMER_handle_t *handle, uint32_t prescaler, MyTIMER_divider_t divider);

/* Imposta uno degli interrupt del timer. Il timer viene fermato quando questa funzione viene eseguita*/
MyLIB_err_t MyTIMER_init_match(
	MyTIMER_handle_t *handle,
	MyTIMER_match_id_t match_id,
	uint32_t interval,
	uint8_t interrupt_flags
);

MyLIB_err_t MyTIMER_set_match_callback(MyTIMER_handle_t *handle, MyTIMER_match_id_t match_id, void_callback_t callback);

/** NO RESET **/
MyLIB_err_t MyTIMER_start(MyTIMER_handle_t *handle);
/** NO RESET **/
MyLIB_err_t MyTIMER_stop(MyTIMER_handle_t *handle);
MyLIB_err_t MyTIMER_reset(MyTIMER_handle_t *handle);
/** RESET + START **/
MyLIB_err_t MyTIMER_restart(MyTIMER_handle_t *handle);

MyTIMER_state_t MyTIMER_get_state(MyTIMER_handle_t *handle);

void MyTIMER_handle_interrupt(MyTIMER_handle_t *handle);