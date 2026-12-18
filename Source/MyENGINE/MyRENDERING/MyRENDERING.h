#pragma once
#include "MyLIB.h"
#include "MyGRAPHICS.h"
#include <stdbool.h>

#define MYRENDERING_GRID_CELL_SIZE_X 8
#define MYRENDERING_GRID_CELL_SIZE_Y 8

#define MYRENDERING_GRID_CELL_NUM_X (MAX_X/MYRENDERING_GRID_CELL_SIZE_X)
#define MYRENDERING_GRID_CELL_NUM_Y (MAX_Y/MYRENDERING_GRID_CELL_SIZE_Y)

#define MYRENDERING_MAX_SPRITES 64

typedef struct {
	uint32_t x;
	uint32_t y;
} MyRENDERING_vec2_uint32_t;

typedef struct {
	const UI_Sprite *sprite_data;
	MyRENDERING_vec2_uint32_t previous_position;
	MyRENDERING_vec2_uint32_t current_position;
	uint16_t z_index;
} MyRENDERING_sprite_t;

typedef MyRENDERING_sprite_t *MyRENDERING_sprite_handle_t;

typedef bool MyRENDERING_draw_grid_t[MYRENDERING_GRID_CELL_NUM_X][MYRENDERING_GRID_CELL_NUM_Y];
typedef MyRENDERING_sprite_t MyRENDERING_sprite_buffer_t[MYRENDERING_MAX_SPRITES];

MyRENDERING_sprite_handle_t MyRENDERING_add_sprite(const UI_Sprite *sprite, uint32_t x, uint32_t y, uint16_t z_index);
MyLIB_err_t MyRENDERING_remove_sprite(MyRENDERING_sprite_handle_t handle);

MyLIB_err_t MyRENDERING_move_sprite(MyRENDERING_sprite_handle_t handle, uint32_t x, uint32_t y);
MyLIB_err_t MyRENDERING_set_z_index(MyRENDERING_sprite_handle_t handle, uint16_t z_index);

MyLIB_err_t MyRENDERING_draw_grid(void);