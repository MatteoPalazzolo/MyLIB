#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "MyCOMMON.h"

typedef enum : uint8_t {
    MYRIT_CLK_DIV4 = 0b00U, 	// 25MHz   0b00: CCLK/4 (default) 
    MYRIT_CLK_DIV1 = 0b01U, 	// 100MHz  0b01: CCLK
    MYRIT_CLK_DIV2 = 0b10U, 	// 50MHz   0b10: CCLK/2
    MYRIT_CLK_DIV8 = 0b11U 		// 12.5MHz 0b11: CCLK/8
} MyRIT_clock_divider_t;



void MyRIT_init(MyRIT_clock_divider_t clock_divider);

void MyRIT_start(void);
void MyRIT_stop(void);
void MyRIT_reset(void);

bool MyRIT_is_running(void);
uint32_t MyRIT_get_counter(void);

void MyRIT_set_match_safe(uint32_t compare_val, uint32_t mask_val);
void MyRIT_set_compare_safe(uint32_t compare_val);
void MyRIT_set_mask_safe(uint32_t mask_val);

void MyRIT_set_callback(void_callback_t callback);



