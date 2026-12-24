#include "MyRENDERER.h"
#include <stddef.h>
#include "MyOBJECT_internal.h"



void MyRENDERER_render(void) {
	struct ctx_object *object_pool = MyOBJECT_get_object_pool_ptr();
	const uint16_t object_pool_len = MyOBJECT_MAX_OBJECTS;
	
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
	
	// foreach object try to draw it
	// 2. Rendering (full redraw all'inizio)
	// MyGRAPHICS_clear(COLOR_BLACK);
	// MyOBJECTS_for_each(draw_object_cb, NULL);
	// MyGRAPHICS_present();
    
}