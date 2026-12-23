#pragma once
#include "MyOBJECT.h"

typedef struct {
	vec2_uint16_t pos;
	vec2_uint16_t size;
} MyOBJECT_transform_t;

struct ctx_object {
	bool has_collider, has_drawable;
	MyOBJECT_transform_t 	transform;
	MyCOLLISIONS_collider_t collider;
	MyDRAWABLE_drawable_t  drawable;
	bool active;
};

struct ctx_object *MyOBJECT_get_object_pool_ptr(void);
