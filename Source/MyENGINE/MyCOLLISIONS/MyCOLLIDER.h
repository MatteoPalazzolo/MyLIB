#pragma once
#include "MySHAPE.h"

/* Tipo della shape (l'ordine conta per la simmetria!) */
typedef enum {
    MYCOLLIDER_SHAPE_RECT = 0,
    MYCOLLIDER_SHAPE_POINT,
    MYCOLLIDER_SHAPE_CIRCLE,
    MYCOLLIDER_SHAPE_DIAMOND
} MyCOLLIDER_shape_type_t;

/* "Shape astratta": occupa solo quanto la shape pi� grande + il tag */
typedef struct {
    MyCOLLIDER_shape_type_t type;
    union {
        MyCOLLIDER_rect_t rect;
        vec2_uint16_t point;
        MyCOLLIDER_circle_t circle;
        MyCOLLIDER_diamond_t diamond;
    } data;
} MyCOLLIDER_shape_t;

/* Collider completo (shape + metadati per broad-phase e layer) */
typedef struct {
    MyCOLLIDER_shape_t shape;
    MyCOLLIDER_rect_t aabb; /* bounding box per il broad-phase */
    uint16_t layer;
    uint16_t mask;
} MyCOLLIDER_collider_t;

/* factories */
MyCOLLIDER_collider_t MyCOLLIDER_make_rect   (vec2_uint16_t pos, vec2_uint16_t size, uint16_t layer, uint16_t mask);
MyCOLLIDER_collider_t MyCOLLIDER_make_point  (vec2_uint16_t point,                   uint16_t layer, uint16_t mask);
MyCOLLIDER_collider_t MyCOLLIDER_make_circle (vec2_uint16_t pos, uint16_t radius,  	 uint16_t layer, uint16_t mask);
MyCOLLIDER_collider_t MyCOLLIDER_make_diamond(vec2_uint16_t pos, uint16_t radius,  	 uint16_t layer, uint16_t mask);

/* collision checks */
bool MyCOLLIDER_is_colliding_mask_phase  (const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b);
bool MyCOLLIDER_is_colliding_aabb_phase  (const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b);
bool MyCOLLIDER_is_colliding_narrow_phase(const MyCOLLIDER_shape_t    *a, const MyCOLLIDER_shape_t *b);
bool MyCOLLIDER_check_colliders          (const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b);
