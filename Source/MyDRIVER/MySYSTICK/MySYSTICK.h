#pragma once
#include "MyCOMMON.h"

typedef struct systick_ctx MySYSTICK_handle_t;

// Inizializzazione implicita
MySYSTICK_handle_t *MySYSTICK_get_handle(void);
// De-inizializza SysTick per evitare problemi di sincronizzazione e lettura
MyLIB_err_t MySYSTICK_set_timescale_unit(MySYSTICK_handle_t *handle, MyLIB_timescale_t timescale);
MyLIB_err_t MySYSTICK_set_timescale_raw(MySYSTICK_handle_t *handle, uint32_t prescaler);
MyLIB_err_t MySYSTICK_set_callback(MySYSTICK_handle_t *handle, void_callback_t callback);

// Attesa attiva
MyLIB_err_t MySYSTICK_wait(MySYSTICK_handle_t *handle, uint32_t interval, MyLIB_timescale_t timescale);
uint32_t MySYSTICK_get_time(MySYSTICK_handle_t *handle, MyLIB_timescale_t timescale);