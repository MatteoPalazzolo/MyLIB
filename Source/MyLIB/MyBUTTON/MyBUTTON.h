#pragma once
#include <stdint.h>
#include "MyCOMMON.h"

/* Switches (pag24): 
 * KEY1 (INT1, SW4), 
 * KEY2 (INT2, SW3), 
 * INT0 (SW2), 
 * RESET (SW1) */

typedef void (*MyBUTTON_callback_t)(void);

#define NUM_BUTTON_IDS 3
typedef enum { MyBUTTON_INT0=0b001, MyBUTTON_KEY1=0b010, MyBUTTON_KEY2=0b100, MyBUTTON_ALL=0b111 } MyBUTTON_ids_t;
#define NUM_BUTTON_EVENTS 2
typedef enum { MyBUTTON_ONCLICK=0b01, MyBUTTON_ONRELEASE=0b10, MyBUTTON_ONALL=0b11 } MyBUTTON_events_t;

MyLIB_err_t MyBUTTON_init(uint8_t button_flags, uint8_t debounce_flags);
MyLIB_err_t MyBUTTON_bind(MyBUTTON_ids_t button_id, MyBUTTON_events_t event_type, MyBUTTON_callback_t callback);

