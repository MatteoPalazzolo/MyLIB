#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "MyGRAPHICS.h"
#include "MyPRIMITIVES.h"
#include "MyENGINE_types.h"

/*
typedef struct {
	uint16_t rows[MyRENDERING_GRID_RESOLUTION];
	uint16_t cols[MyRENDERING_GRID_RESOLUTION];
	// merged cells someway
} MyRENDERING_grid_t;
*/

#define MyRENDERING_GRID_MAX_CELLS 64
typedef struct {
	MyCOLLISIONS_rect_t cell_list[MyRENDERING_GRID_MAX_CELLS];
	uint16_t 			cell_list_len;
} MyRENDERING_grid_t;

typedef enum {
	MyRENDERING_COMPONENT_IMAGE,
	MyRENDERING_COMPONENT_VIDEO,
	MyRENDERING_COMPONENT_COLOR,
	MyRENDERING_COMPONENT_TEXT
} MyRENDERING_component_t;

typedef struct {
	uint8_t 				*bitmap_ptr;
	MyGRAPHICS_palette_t 	*palette_ptr;
	vec2_uint16_t 			 native_size;
} MyRENDERING_image_component_t;

typedef struct {
	uint8_t 				*bitmap_ptr;
	MyGRAPHICS_palette_t 	*palette_ptr;
	vec2_uint16_t 			 native_size;
	uint16_t 				 frame_count;
} MyRENDERING_video_component_t;

typedef struct {
	MyGRAPHICS_color_t		 color;
} MyRENDERING_color_component_t;

typedef struct {
	const char 				*text;
	MyGRAPHICS_font_t		 font;
	MyGRAPHICS_color_t 		 text_color;
	MyGRAPHICS_color_t 		 bg_color;
	UI_AlignH 				 alignment_h;
	UI_AlignV 				 alignment_v;
} MyRENDERING_text_component_t;

typedef struct {
	vec2_uint16_t pos;
	vec2_uint16_t prev_pos;
	vec2_uint16_t size;
	vec2_uint16_t prev_size;
	MyRENDERING_component_t component_type;
	union {
		MyRENDERING_image_component_t *image_ptr;
		MyRENDERING_video_component_t *video_ptr;
		MyRENDERING_color_component_t *color_ptr;
		MyRENDERING_text_component_t  *text_ptr;
	};
	uint16_t z_index;
	bool needs_redraw;
} MyRENDERING_drawable_t;
