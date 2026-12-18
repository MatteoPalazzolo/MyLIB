#pragma once
#include "MyLIB.h"

#define SystemCoreClock 100000000

typedef uint32_t MySYSTICK_time_t;

typedef enum {
	MySYSTICK_US = SystemCoreClock/,
	MySYSTICK_MS,
	MySYSTICK_S
} MySYSTICK_timescale_t;

MyLIB_err_t MySYSTICK_init(MySYSTICK_timescale_t timescale);
MySYSTICK_timescale_t MySYSTICK_get_timescale();
MySYSTICK_time_t MySYSTICK_get_time();