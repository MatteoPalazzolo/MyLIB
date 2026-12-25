#pragma once
#include <stdint.h>

typedef enum {
	MYGRAPHICS_LCD = 0,
	MYGRAPHICS_SURFACE
} MyGRAPHICS_target_type_t;

typedef struct {
	MyGRAPHICS_target_type_t target_type;
	union {
		
	} target_data;
} MyGRAPHICS_target_t;

MyGRAPHICS_target_t *MyGRAPHICS_get_screen_handle(void);

MyGRAPHICS_target_t *MyGRAPHICS_make_surface_target(uint16_t *pixels, int w, int h, int stride);