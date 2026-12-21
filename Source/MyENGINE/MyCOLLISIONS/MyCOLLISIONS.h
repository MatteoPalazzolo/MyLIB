#pragma once
#include "MyPRIMITIVES.h"

/* Tipo della shape (l'ordine conta per la simmetria!) */
typedef enum {
    MYCOLLISIONS_SHAPE_RECT = 0,
    MYCOLLISIONS_SHAPE_POINT,
    MYCOLLISIONS_SHAPE_CIRCLE,
    MYCOLLISIONS_SHAPE_DIAMOND
} MyCOLLISIONS_shape_type_t;

/* "Shape astratta": occupa solo quanto la shape più grande + il tag */
typedef struct {
    MyCOLLISIONS_shape_type_t type;
    union {
        MyCOLLISIONS_rect_t rect;
        vec2_uint16_t point;
        MyCOLLISIONS_circle_t circle;
        MyCOLLISIONS_diamond_t diamond;
    } data;
} MyCOLLISIONS_shape_t;

/* Collider completo (shape + metadati per broad-phase e layer) */
typedef struct {
    MyCOLLISIONS_shape_t shape;
    MyCOLLISIONS_rect_t aabb; /* bounding box per il broad-phase */
    uint16_t layer;
    uint16_t mask;
} MyCOLLISIONS_collider_t;

bool MyCOLLISIONS_is_colliding(const MyCOLLISIONS_shape_t *a, const MyCOLLISIONS_shape_t *b);

/* factories */
MyCOLLISIONS_collider_t MyCOLLISIONS_make_rect   ( MyCOLLISIONS_rect_t rect, 		uint16_t layer, uint16_t mask );
MyCOLLISIONS_collider_t MyCOLLISIONS_make_point  ( vec2_uint16_t point, 			uint16_t layer, uint16_t mask );
MyCOLLISIONS_collider_t MyCOLLISIONS_make_circle ( MyCOLLISIONS_circle_t circle,  	uint16_t layer, uint16_t mask );
MyCOLLISIONS_collider_t MyCOLLISIONS_make_diamond( MyCOLLISIONS_diamond_t diamond, 	uint16_t layer, uint16_t mask );

/* collision checks */
bool MyCOLLISIONS_is_colliding_mask_phase  (const MyCOLLISIONS_collider_t *a, const MyCOLLISIONS_collider_t *b);
bool MyCOLLISIONS_is_colliding_aabb_phase  (const MyCOLLISIONS_collider_t *a, const MyCOLLISIONS_collider_t *b);
bool MyCOLLISIONS_is_colliding_narrow_phase(const MyCOLLISIONS_shape_t *a,    const MyCOLLISIONS_shape_t *b);
bool MyCOLLISIONS_check_colliders          (const MyCOLLISIONS_collider_t *a, const MyCOLLISIONS_collider_t *b);
