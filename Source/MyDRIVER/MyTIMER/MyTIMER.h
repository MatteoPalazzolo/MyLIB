#pragma once
#include "LPC17xx.h"
#include "MyCOMMON.h"
#include <stdbool.h>

#define MYTIMER_NUM_TIMERS 4
#define MYTIMER_NUM_INTERRUPTS 4

typedef enum {
	MYTIMER_ID_0 = 0,
	MYTIMER_ID_1 = 1,
	MYTIMER_ID_2 = 2,
	MYTIMER_ID_3 = 3
} MyTIMER_id_t;

typedef enum {
	MYTIMER_MATCH_0 = 0,
	MYTIMER_MATCH_1 = 1,
	MYTIMER_MATCH_2 = 2,
	MYTIMER_MATCH_3 = 3
} MyTIMER_match_id_t;

typedef enum {
	MYTIMER_GENERATE_INTERRUPT = (1 << 0),
	MYTIMER_RESET_AFTER = (1 << 1),
	MYTIMER_STOP_AFTER = (1 << 2)
} MyTIMER_match_flag_t;

typedef enum {
	MYTIMER_DIVIDER_FULL = 1,
	MYTIMER_DIVIDER_HALF = 2,
	MYTIMER_DIVIDER_FOURTH = 0,
	MYTIMER_DIVIDER_EIGHTH = 3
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