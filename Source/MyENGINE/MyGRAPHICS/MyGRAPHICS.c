#include "MyGRAPHICS.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "MyLCD.h"
#include "MyGRAPHICS_surface.h"

/*********************************
  Ops Setup
*********************************/
static void lcd_op_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color) {
    LCD_draw_point(x, y, color);
}

static void lcd_op_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color) {
    LCD_draw_rect(x, y, w, h, color);
}

static void lcd_op_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                               uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride) {
    LCD_draw_sprite(x, y, w, h, buffer, stride);
}

static const MyGRAPHICS_ops_t s_lcd_ops = {
    .draw_point  = lcd_op_draw_point,
    .draw_rect 	 = lcd_op_draw_rect,
    .draw_sprite = lcd_op_draw_sprite,
};

static const MyGRAPHICS_ops_t s_surface_ops = {
    .draw_point  = surf_op_draw_point,
    .draw_rect   = surf_op_draw_rect,
    .draw_sprite = surf_op_draw_sprite,
};

static const MyGRAPHICS_ops_t *get_target_ops(MyGRAPHICS_target_t target) {
    if ( target == NULL || !target->is_use ) return NULL;
    switch (target->target_type) {
        case MYGRAPHICS_TARGET_LCD:     return target->ops;
        case MYGRAPHICS_TARGET_SURFACE: return target->ops;
        default:                        return NULL;
    }
}

/*********************************
  Acquire, Create and Release
*********************************/
static struct ctx_target targets_buffer[MYGRAPHICS_MAX_TARGETS] = {
	(struct ctx_target){
		.target_type = MYGRAPHICS_TARGET_LCD,
		.target_data = { .lcd = (MyGRAPHICS_target_lcd_t){0} },
		.is_use = true
	},
	{0}
};

static bool s_screen_is_init = false;
MyGRAPHICS_target_t MyGRAPHICS_acquire_screen_target(void) {
	if (!s_screen_is_init) {
		LCD_init();
		s_screen_is_init = true;
	}
	return &targets_buffer[0];
}

MyGRAPHICS_target_t MyGRAPHICS_create_surface_target(uint16_t *buffer, uint16_t width, uint16_t height, int32_t stride) {
	if ( buffer == NULL || width == 0 || height == 0 || stride == 0 ) return NULL;
	for (size_t i = 1; i < MYGRAPHICS_MAX_TARGETS; i++) {
		if (targets_buffer[i].is_use) continue;
		
		targets_buffer[i] = (struct ctx_target){
			.target_type = MYGRAPHICS_TARGET_SURFACE,
			.target_data = { .surface = (MyGRAPHICS_target_surface_t){
				.buffer = buffer, 
				.width  = width, 
				.height = height, 
				.stride = stride
			} },
			.is_use = true
		};
		
		return &targets_buffer[i];
	}
	return NULL;
}

void MyGRAPHICS_release_target(MyGRAPHICS_target_t target) {
	if ( target==NULL || !target->is_use ) return;
	switch (target->target_type) {
		case MYGRAPHICS_TARGET_LCD:
			break; // no-op
		case MYGRAPHICS_TARGET_SURFACE:
			target->is_use = false;
			break;
	}
}


/*********************************
  Common Methods
*********************************/

