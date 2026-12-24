#pragma once
#include "MySHAPE.h"

/* Tipo della shape (l'ordine conta per la simmetria!) */
typedef enum {
    MYCOLLIDER_SHAPE_RECT = 0,
    MYCOLLIDER_SHAPE_POINT,
    MYCOLLIDER_SHAPE_CIRCLE,
    MYCOLLIDER_SHAPE_DIAMOND
} MyCOLLIDER_shape_type_t;

/* "Shape astratta": occupa solo quanto la shape più grande + il tag */
typedef struct {
    MyCOLLIDER_shape_type_t type;
    union {
        MySHAPE_rect_t rect;
        vec2_int16_t point;
        MySHAPE_circle_t circle;
        MySHAPE_diamond_t diamond;
    } data;
} MyCOLLIDER_shape_t;

/* Collider completo (shape + metadati per broad-phase e layer).
 * Le coordinate di shape/aabb sono LOCALI all'oggetto: prima dell'uso nelle
 * collisioni vanno traslate con MyCOLLIDER_translate(..., transform.pos). */
typedef struct {
    MyCOLLIDER_shape_t shape;
    MySHAPE_rect_t aabb; /* bounding box per il broad-phase, in coordinate locali */
    uint16_t layer;
    uint16_t mask;
} MyCOLLIDER_collider_t;

/* factories (coordinate locali, possono essere negative) */
MyCOLLIDER_collider_t MyCOLLIDER_make_rect   (vec2_int16_t pos, vec2_uint16_t size, uint16_t layer, uint16_t mask);
MyCOLLIDER_collider_t MyCOLLIDER_make_point  (vec2_int16_t point,                   uint16_t layer, uint16_t mask);
MyCOLLIDER_collider_t MyCOLLIDER_make_circle (vec2_int16_t pos, uint16_t radius,     uint16_t layer, uint16_t mask);
MyCOLLIDER_collider_t MyCOLLIDER_make_diamond(vec2_int16_t pos, uint16_t radius,     uint16_t layer, uint16_t mask);

/* Restituisce una copia del collider traslata di offset (tipicamente transform.pos).
 * Il collider originale non viene modificato. */
MyCOLLIDER_collider_t MyCOLLIDER_translate(MyCOLLIDER_collider_t collider, vec2_int16_t offset);

/* collision checks (si aspettano collider già in coordinate mondo) */
bool MyCOLLIDER_is_colliding_mask_phase  (const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b);
bool MyCOLLIDER_is_colliding_aabb_phase  (const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b);
bool MyCOLLIDER_is_colliding_narrow_phase(const MyCOLLIDER_shape_t    *a, const MyCOLLIDER_shape_t *b);
bool MyCOLLIDER_check_colliders          (const MyCOLLIDER_collider_t *a, const MyCOLLIDER_collider_t *b);
