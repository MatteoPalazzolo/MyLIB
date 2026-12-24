#include "MyRENDERER.h"
#include <stddef.h>
#include <stdio.h>
#include "MyOBJECT_internal.h"

//py: __import__("math").gcd(320,240) == 80
#define MyRENDERER_GRID_RESOLUTION 40

#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 320

#define CELL_SIZE 40
#define CELL_COLS (SCREEN_WIDTH /CELL_SIZE)
#define CELL_ROWS (SCREEN_HEIGHT/CELL_SIZE)
#define CELL_NUMS (CELL_ROWS	*CELL_COLS)

static void demo_full_screen_redraw() {
	struct ctx_object *object_pool = MyOBJECT_get_object_pool_ptr();
	
	MyGRAPHICS_clear_screen(MYGRAPHICS_COLOR_CYAN);	
	for (size_t i = 0; i < MyOBJECT_MAX_OBJECTS; i++) {
		struct ctx_object *obj = &object_pool[i];
		if (obj->active && obj->has_drawable) {
			switch (obj->drawable.component_type) {
				
				case MyDRAWABLE_COMPONENT_RAW_IMAGE:
					MyGRAPHICS_draw_sprite(
						obj->transform.pos.x, 
						obj->transform.pos.y,
						obj->drawable.component.raw_image_ptr.native_size.x,
						obj->drawable.component.raw_image_ptr.native_size.y,
						obj->drawable.component.raw_image_ptr.bitstream_ptr);
					break;
			
				case MyDRAWABLE_COMPONENT_COLOR:
					MyGRAPHICS_draw_rect(
						obj->transform.pos.x, 
						obj->transform.pos.y,
						obj->transform.size.x,
						obj->transform.size.y,
						obj->drawable.component.color);
					break;
		
				default: break;
			
			}			
			
		}
	}

}

const uint16_t object_pool_len = MyOBJECT_MAX_OBJECTS;	
struct ctx_object *object_pool_ptr = NULL;
static uint16_t dirty_grid[CELL_NUMS] = {0};

static void foreach_cell(MySHAPE_rect_t cell) {
	// check all sprites and see if their object size and pos overlap with the current cell
	for (size_t i = 0; i < MyOBJECT_MAX_OBJECTS; i++) {
		if (!object_pool_ptr[i].active) continue;
		
		bool colliding = MySHAPE_is_colliding_rect_rect(cell, (MySHAPE_rect_t){
			object_pool_ptr[i].transform.pos, 
			object_pool_ptr[i].transform.size
		});
		
	}
	
}

void MyRENDERER_render(void) {
	if (object_pool_ptr == NULL) 
		object_pool_ptr = MyOBJECT_get_object_pool_ptr();
	
	// iterate on each cell
	for (size_t i = 0; i < CELL_NUMS; i++) {
		MySHAPE_rect_t cell = (MySHAPE_rect_t){
			(vec2_uint16_t){
				(i % CELL_COLS) * CELL_SIZE, 
				(i / CELL_COLS) * CELL_SIZE
			},
			(vec2_uint16_t){CELL_SIZE, CELL_SIZE}
		};
		
		foreach_cell(cell);
		
	}
	
	// foreach object try to draw it
	// 2. Rendering (full redraw all'inizio)
	// MyGRAPHICS_clear(COLOR_BLACK);
	// MyOBJECTS_for_each(draw_object_cb, NULL);
	// MyGRAPHICS_present();
    
}

// printf("rect[%zu] pos=(%u,%u) size=(%u,%u)\n", i, cell.pos.x, cell.pos.y, cell.size.x, cell.size.y);