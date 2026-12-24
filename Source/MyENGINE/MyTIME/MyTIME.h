#pragma once
#include "MyDRIVER.h"

#define MYTIME_MAX_VTIMERS 32
#define MYTIME_MAX_VTIMER_CALLBACKS 16
#define MYTIME_MAX_CALLBACK_EXECUTION_TIME_MS 4

typedef enum {
	MYTIME_INTERRUPT,
	MYTIME_SYNC
} MyTIME_vtimer_mode_t;

typedef struct vtimer_ctx *MyTIME_vtimer_t;
typedef void (*MyTIME_vtimer_callback_t)(void);

MyTIME_vtimer_t MyTIME_create_vtimer(
	MyTIME_vtimer_mode_t vtimer_mode,
	bool repeat,
	uint32_t interval,
	MyTIME_vtimer_callback_t callback
);
MyLIB_err_t MyTIME_destroy_vtimer(MyTIME_vtimer_t vtimer);

MyLIB_err_t MyTIME_start_vtimer(MyTIME_vtimer_t vtimer);
MyLIB_err_t MyTIME_stop_vtimer(MyTIME_vtimer_t vtimer);

void MyTIME_sync_handler(void);
void MyTIME_interrupt_handler(void);
	
uint32_t MyTIME_get_delta_time(void);