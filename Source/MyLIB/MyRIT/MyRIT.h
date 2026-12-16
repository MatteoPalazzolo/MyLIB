#pragma once
#include <stdint.h>
#include "MyCOMMON.h"

typedef void (*MyRIT_callback_t)(void);

void MyRIT_init(void);

void MyRIT_enable(void);
void MyRIT_disable(void);
void MyRIT_reset(void);

MyLIB_err_t MyRIT_bind(MyRIT_callback_t callback, uint32_t period_ticks, uint32_t offset_ticks);
MyLIB_err_t MyRIT_unbind(MyRIT_callback_t callback);
