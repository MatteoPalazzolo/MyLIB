#pragma once
#include <stdint.h>
#include "LPC17xx.h"

#define MYLED_NUM 8U

void MyLED_init(void);
void MyLED_deinit(void);

void MyLED_on(uint8_t index);
void MyLED_off(uint8_t index);
void MyLED_toggle(uint8_t index);
void MyLED_out(uint8_t value);

static inline uint8_t MyLED_get_state(void) {
    return (uint8_t)(LPC_GPIO2->FIOPIN & 0xFFU);
}