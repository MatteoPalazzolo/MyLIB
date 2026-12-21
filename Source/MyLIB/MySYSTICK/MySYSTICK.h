#pragma once
#include "MyCOMMON.h"

#define SystemCoreClock 100000000
#define MYSYSTICK_MS_TIMESCALE (SystemCoreClock / 1000)

typedef uint32_t MySYSTICK_time_t;

typedef uint32_t MySYSTICK_timescale_t;

typedef void (*MySYSTICK_handler_t)(void);

MyLIB_err_t MySYSTICK_init(MySYSTICK_timescale_t timescale);

MySYSTICK_timescale_t MySYSTICK_get_timescale();
MySYSTICK_time_t MySYSTICK_get_time(MySYSTICK_timescale_t timescale);

MyLIB_err_t MySYSTICK_set_handler(MySYSTICK_handler_t callback);

void MySYSTICK_wait(uint32_t time, MySYSTICK_timescale_t timescale);