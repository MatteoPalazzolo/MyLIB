#pragma once

typedef void (*void_callback_t)(void);

void MyEVENTS_add_callback(void_callback_t);

void MyEVENTS_run_events();