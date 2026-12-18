#pragma once
#include <stdint.h>
#include "MyCOMMON.h"

void MyRIT_init(void);

void MyRIT_set_compare_value(uint32_t value); // default: 0xFFFFFFFF
void MyRIT_set_compare_mask(uint32_t mask);   // default: 0
uint32_t MyRIT_get_counter();			      // default: 0

void MyRIT_enable(void);
void MyRIT_disable(void);
void MyRIT_reset(void);

MyLIB_err_t MyRIT_bind(void_callback_t callback, uint32_t period_ticks, uint32_t offset_ticks);
MyLIB_err_t MyRIT_unbind(void_callback_t callback);
