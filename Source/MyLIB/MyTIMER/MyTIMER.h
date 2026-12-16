#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "LPC17xx.h"
#include "MyCOMMON.h"

/* Timer ( 02_UM10360_user_manual - pag. 57 ): 
 * PCLK_TIMER0 Peripheral clock selection for TIMER0.
 * PCLK_TIMER1 Peripheral clock selection for TIMER1.
 * PCLK_TIMER2 Peripheral clock selection for TIMER2.
 * PCLK_TIMER3 Peripheral clock selection for TIMER3.
 */
 
#define MYTIMER_CORE_CLOCK_HZ 100000000UL /* 100 MHz standard LandTiger */

typedef enum {
    MyTIMER_T0  = 0b0001U,
    MyTIMER_T1  = 0b0010U,
    MyTIMER_T2  = 0b0100U,
    MyTIMER_T3  = 0b1000U
} MyTIMER_ids_t;

typedef enum {
    MyTIMER_MR0 = 0U,
    MyTIMER_MR1 = 1U,
    MyTIMER_MR2 = 2U,
    MyTIMER_MR3 = 3U
} MyTIMER_match_reg_t;

typedef enum {
    MyTIMER_MODE_INT   = 0b001U,
    MyTIMER_MODE_RESET = 0b010U,
    MyTIMER_MODE_STOP  = 0b100U,
    MyTIMER_MODE_ALL   = 0b111U
} MyTIMER_match_modes_t;

typedef enum {
    MyTIMER_DIV_4 = 0U, //   25 MHz (Default hardware al reset)
    MyTIMER_DIV_1 = 1U, //  100 MHz (Massima precisione)
    MyTIMER_DIV_2 = 2U, //   50 MHz
    MyTIMER_DIV_8 = 3U  // 12.5 MHz
} MyTIMER_divider_t;

typedef void (*MyTIMER_callback_t)(void);

void MyTIMER_init  (uint8_t timer_flags);
void MyTIMER_deinit(uint8_t timer_flags);
void MyTIMER_start (uint8_t timer_flags);
void MyTIMER_stop  (uint8_t timer_flags);
void MyTIMER_reset (uint8_t timer_flags);

void MyTIMER_set_timers(
		uint8_t 			  			timer_flags, 
		MyTIMER_divider_t 		divider, 
		uint32_t 							prescaler
);

void MyTIMER_set_timers_by_resolution(
		uint8_t 							timer_flags, 
		uint32_t 							resolution_us
);

MyLIB_err_t MyTIMER_set_match(
		MyTIMER_ids_t 				timer_id, 
		MyTIMER_match_reg_t 	match_id,
		uint32_t 							match_ticks, 
		uint8_t							  match_mode_flags, 
		MyTIMER_callback_t 		callback
);
